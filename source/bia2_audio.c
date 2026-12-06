/* bia2_audio.c -- GLMediaPlayer, answered natively.
 *
 * libbia2.so makes every sound through the Java class GLMediaPlayer, whose
 * 31 static methods are looked up in GLMediaPlayer_nativeInit(). The Android
 * behaviour (GLMediaPlayer.java / ac.java from 1.0.4) is reproduced here:
 *
 *  - Sounds are ids 0..nativeGetTotalSounds()-1 (0x547), file
 *    /sdcard/gameloft/games/bia2/sounds/sound_%04d.ogg.
 *  - "Sound" = SoundPool: one voice per id, decoded up front when small.
 *  - "Music" = MediaPlayer: streamed, optional loop.
 *  - "Voice" = GLAsyncPlayer: a streamed one-shot.
 *  - isSoundLoaded()/isMusicLoaded() return 0 when loaded, -1 when not.
 *
 * The mixer is a 48 kHz stereo s16 pump on rt_audout, with linear
 * resampling (the .ogg files are 22050 Hz mono and 44100 Hz stereo).
 * Adapted from the PS Vita port's source/audio.c. MIT.
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <switch.h>

#include "dcr_path.h"
#include "rt_audout.h"
#include "util.h"

#include "bia2.h"
#include "bia2_audio.h"

#define STB_VORBIS_HEADER_ONLY
#include "stb_vorbis.c"

#define SOUNDS_DIR "/sdcard/gameloft/games/bia2/sounds/"
#define MIX_RATE 48000
#define MIX_MAX 1024
#define MAX_VOICES 32
#define MAX_DECODED_BYTES (1024 * 1024)
#define STREAM_CHUNK 2048

enum {
  MS_NONE = 0,
  MS_RELEASED = 1,
  MS_PREPARING = 4,
  MS_PREPARED = 5,
  MS_PLAYING = 6,
  MS_STOPPED = 7,
  MS_PAUSED = 8,
  MS_COMPLETED = 9,
};

typedef struct {
  int loaded;
  int16_t *pcm;
  int frames;
  int channels;
  int rate;
  int duration_ms;
} Sample;

typedef struct {
  int active;
  int paused;
  int sound_id;
  float volume;
  float rate_mul;
  int loop;
  const Sample *sample;
  stb_vorbis *vorbis;
  int16_t stream_buf[STREAM_CHUNK * 2];
  int stream_frames;
  int eof;
  int channels;
  int rate;
  double pos;
  uint64_t start_ms;
} Voice;

typedef struct {
  int state;
  int loop;
  float volume;
  int voice;
} Music;

static Sample s_samples[BIA2_NUM_SOUNDS];
static Music s_music[BIA2_NUM_SOUNDS];
static int s_sfx_voice[BIA2_NUM_SOUNDS];
static int s_async_voice = -1;
static int s_pool_ready;
static int s_sound_ready[BIA2_NUM_SOUNDS];
static Voice s_voices[MAX_VOICES];
static Mutex s_lock;
static int s_started;
static int s_pump_manual;

static uint64_t now_ms(void) { return armTicksToNs(armGetSystemTick()) / 1000000ULL; }

static int valid_id(int id) {
  if (id < 0 || id >= BIA2_NUM_SOUNDS) {
    debugPrintf("[audio] id %d out of range\n", id);
    return 0;
  }
  return 1;
}

static void sound_path(int id, char *buf, size_t size) {
  char android[192];
  snprintf(android, sizeof android, SOUNDS_DIR "sound_%04d.ogg", id);
  const char *p = dcr_translate_path(android, buf, size);
  if (p != buf)
    snprintf(buf, size, "%s", p);
}

static void voice_release(int v) {
  Voice *voice = &s_voices[v];
  if (voice->vorbis)
    stb_vorbis_close(voice->vorbis);
  const int id = voice->sound_id;
  if (id >= 0 && id < BIA2_NUM_SOUNDS) {
    if (s_sfx_voice[id] == v)
      s_sfx_voice[id] = -1;
    if (s_music[id].voice == v)
      s_music[id].voice = -1;
  }
  if (s_async_voice == v)
    s_async_voice = -1;
  memset(voice, 0, sizeof(*voice));
  voice->sound_id = -1;
}

static int voice_alloc(void) {
  for (int v = 0; v < MAX_VOICES; v++)
    if (!s_voices[v].active)
      return v;
  int oldest = -1;
  for (int v = 0; v < MAX_VOICES; v++) {
    const int id = s_voices[v].sound_id;
    if (id >= 0 && id < BIA2_NUM_SOUNDS && s_music[id].voice == v)
      continue;
    if (oldest < 0 || s_voices[v].start_ms < s_voices[oldest].start_ms)
      oldest = v;
  }
  if (oldest >= 0)
    voice_release(oldest);
  return oldest;
}

static int voice_start_stream(int id, float volume, int loop) {
  char path[512];
  sound_path(id, path, sizeof path);
  int err = 0;
  stb_vorbis *vorbis = stb_vorbis_open_filename(path, &err, NULL);
  if (!vorbis) {
    debugPrintf("[audio] can't open %s (stb_vorbis error %d)\n", path, err);
    return -1;
  }
  const int v = voice_alloc();
  if (v < 0) {
    stb_vorbis_close(vorbis);
    return -1;
  }
  stb_vorbis_info info = stb_vorbis_get_info(vorbis);
  Voice *voice = &s_voices[v];
  voice->active = 1;
  voice->sound_id = id;
  voice->volume = volume;
  voice->rate_mul = 1.0f;
  voice->loop = loop;
  voice->vorbis = vorbis;
  voice->channels = info.channels > 1 ? 2 : 1;
  voice->rate = info.sample_rate;
  voice->start_ms = now_ms();
  return v;
}

static int voice_start_sample(int id, float volume) {
  const Sample *sample = &s_samples[id];
  if (!sample->pcm)
    return voice_start_stream(id, volume, 0);
  const int v = voice_alloc();
  if (v < 0)
    return -1;
  Voice *voice = &s_voices[v];
  voice->active = 1;
  voice->sound_id = id;
  voice->volume = volume;
  voice->rate_mul = 1.0f;
  voice->sample = sample;
  voice->channels = sample->channels;
  voice->rate = sample->rate;
  voice->start_ms = now_ms();
  return v;
}

static void stream_refill(Voice *voice) {
  int got = stb_vorbis_get_samples_short_interleaved(voice->vorbis, voice->channels,
                                                     voice->stream_buf,
                                                     STREAM_CHUNK * voice->channels);
  if (got <= 0 && voice->loop) {
    stb_vorbis_seek_start(voice->vorbis);
    got = stb_vorbis_get_samples_short_interleaved(voice->vorbis, voice->channels,
                                                   voice->stream_buf,
                                                   STREAM_CHUNK * voice->channels);
  }
  voice->stream_frames = got > 0 ? got : 0;
  voice->eof = got <= 0;
}

static int voice_mix(Voice *voice, int32_t *acc, int frames) {
  const double step = (double)voice->rate * voice->rate_mul / MIX_RATE;
  int vol = (int)(voice->volume * 256.0f);
  if (vol < 0) vol = 0;
  if (vol > 256) vol = 256;

  for (int f = 0; f < frames; f++) {
    const int16_t *src;
    int avail;
    if (voice->sample) {
      src = voice->sample->pcm;
      avail = voice->sample->frames;
    } else {
      if ((int)voice->pos >= voice->stream_frames) {
        voice->pos -= voice->stream_frames;
        stream_refill(voice);
        if (voice->eof)
          return 0;
      }
      src = voice->stream_buf;
      avail = voice->stream_frames;
    }
    const int i = (int)voice->pos;
    if (i >= avail)
      return 0;
    const float frac = (float)(voice->pos - (double)i);
    int l, r;
    if (voice->channels == 2) {
      l = src[i * 2];
      r = src[i * 2 + 1];
      if (i + 1 < avail) {
        const int l1 = src[(i + 1) * 2], r1 = src[(i + 1) * 2 + 1];
        l += (int)((l1 - l) * frac);
        r += (int)((r1 - r) * frac);
      }
    } else {
      l = src[i];
      r = l;
      if (i + 1 < avail) {
        const int s1 = src[i + 1];
        l = l + (int)((s1 - l) * frac);
        r = l;
      }
    }
    acc[f * 2] += (l * vol) >> 8;
    acc[f * 2 + 1] += (r * vol) >> 8;
    voice->pos += step;
  }
  return 1;
}

static void pump_fill(int16_t *out, int frames, void *ud) {
  (void)ud;
  static int32_t acc[MIX_MAX * 2];
  if (frames > MIX_MAX)
    frames = MIX_MAX;
  memset(acc, 0, (size_t)frames * 2u * sizeof acc[0]);

  mutexLock(&s_lock);
  for (int v = 0; v < MAX_VOICES; v++) {
    Voice *voice = &s_voices[v];
    if (!voice->active || voice->paused)
      continue;
    if (!voice_mix(voice, acc, frames)) {
      const int id = voice->sound_id;
      if (id >= 0 && id < BIA2_NUM_SOUNDS && s_music[id].voice == v)
        s_music[id].state = MS_COMPLETED;
      voice_release(v);
    }
  }
  mutexUnlock(&s_lock);

  for (int i = 0; i < frames * 2; i++) {
    /* 32 voices at full scale can sum past s16; a fixed 3/4 headroom keeps
     * gunfire from hard-clipping (the audible crackle on the first build). */
    int s = acc[i] * 3 / 4;
    if (s > 32767) s = 32767;
    if (s < -32768) s = -32768;
    out[i] = (int16_t)s;
  }
}

void bia2_audio_init(void) {
  mutexInit(&s_lock);
  for (int i = 0; i < BIA2_NUM_SOUNDS; i++) {
    s_sfx_voice[i] = -1;
    s_music[i].voice = -1;
    s_samples[i].duration_ms = -1;
  }
  for (int v = 0; v < MAX_VOICES; v++)
    s_voices[v].sound_id = -1;
  s_pool_ready = 1;
  if (rt_audout_open() != 0) {
    debugPrintf("[audio] audout open failed; no sound\n");
    return;
  }
  /* A real mixer thread. The old main-thread pump only submitted while the
   * game rendered; a 1.8 s load frame starved audout and produced a loud pop
   * when it resumed. Fall back to the main thread only if the thread cannot
   * be created (emulators). */
  if (rt_audout_pump_start(pump_fill, NULL, 0x2A, -2) == 0) {
    s_pump_manual = 0;
    debugPrintf("[audio] mixer thread running (%u Hz, %d voices, %d sounds)\n",
                rt_audout_rate(), MAX_VOICES, BIA2_NUM_SOUNDS);
  } else {
    s_pump_manual = 1;
    debugPrintf("[audio] mixer up (main thread fallback): %u Hz, %d voices, %d sounds\n",
                rt_audout_rate(), MAX_VOICES, BIA2_NUM_SOUNDS);
  }
  s_started = 1;
}

void bia2_audio_shutdown(void) {
  if (!s_started)
    return;
  rt_audout_pump_stop();
  s_pump_manual = 0;
  mutexLock(&s_lock);
  for (int v = 0; v < MAX_VOICES; v++)
    if (s_voices[v].active)
      voice_release(v);
  for (int i = 0; i < BIA2_NUM_SOUNDS; i++)
    if (s_samples[i].pcm) {
      free(s_samples[i].pcm);
      s_samples[i].pcm = NULL;
    }
  mutexUnlock(&s_lock);
  s_started = 0;
}

void bia2_audio_frame(void) {
  if (!s_started || !s_pump_manual)
    return;
  static int16_t buf[RT_AUDOUT_FRAMES * 2];
  static int owed;
  /* One 512-frame buffer per 60 Hz frame is less than the 800 frames the
   * device consumes; two is more. Carry the fraction so the queue stays at
   * the right depth without over-submitting and blocking. */
  const int per_frame = (int)(rt_audout_rate() / (g_bia2_cfg.fps60 ? 60u : 30u));
  owed += per_frame;
  while (owed >= (int)RT_AUDOUT_FRAMES) {
    pump_fill(buf, RT_AUDOUT_FRAMES, NULL);
    rt_audout_submit(buf);
    owed -= (int)RT_AUDOUT_FRAMES;
  }
}

static void sample_free_locked(int id) {
  Sample *sample = &s_samples[id];
  if (s_sfx_voice[id] >= 0)
    voice_release(s_sfx_voice[id]);
  for (int v = 0; v < MAX_VOICES; v++)
    if (s_voices[v].active && s_voices[v].sample == sample)
      voice_release(v);
  free(sample->pcm);
  sample->pcm = NULL;
  sample->loaded = 0;
}

static void sample_load(int id) {
  if (!s_pool_ready || s_samples[id].loaded)
    return;
  char path[512];
  sound_path(id, path, sizeof path);
  const uint64_t t0 = now_ms();

  int err = 0;
  stb_vorbis *vorbis = stb_vorbis_open_filename(path, &err, NULL);
  if (!vorbis) {
    debugPrintf("[audio] loadSound(%d): can't open %s (error %d)\n", id, path, err);
    return;
  }
  stb_vorbis_info info = stb_vorbis_get_info(vorbis);
  const int channels = info.channels > 1 ? 2 : 1;
  int frames = (int)stb_vorbis_stream_length_in_samples(vorbis);
  int16_t *pcm = NULL;
  if (frames > 0 && (size_t)frames * (size_t)channels * 2u <= MAX_DECODED_BYTES) {
    pcm = malloc((size_t)frames * (size_t)channels * 2u);
    if (pcm) {
      const int got =
          stb_vorbis_get_samples_short_interleaved(vorbis, channels, pcm, frames * channels);
      frames = got > 0 ? got : 0;
    }
  }
  stb_vorbis_close(vorbis);

  mutexLock(&s_lock);
  Sample *sample = &s_samples[id];
  sample->pcm = pcm;
  sample->frames = frames;
  sample->channels = channels;
  sample->rate = info.sample_rate;
  if (sample->duration_ms < 0 && info.sample_rate > 0)
    sample->duration_ms = (int)((int64_t)frames * 1000 / info.sample_rate);
  sample->loaded = 1;
  mutexUnlock(&s_lock);
  debugPrintf("[audio] loadSound(%d): %d frames @ %d Hz x%d, %s, %llu ms\n", id, frames,
              info.sample_rate, channels, pcm ? "decoded" : "streamed",
              (unsigned long long)(now_ms() - t0));
}

int bia2_audio_is_sound_loaded(int id) {
  if (!valid_id(id))
    return -1;
  return (s_pool_ready && s_samples[id].loaded) ? 0 : -1;
}

void bia2_audio_load_sound(int id) {
  if (valid_id(id))
    sample_load(id);
}

void bia2_audio_unload_sound(int id) {
  if (!valid_id(id) || !s_pool_ready)
    return;
  mutexLock(&s_lock);
  sample_free_locked(id);
  mutexUnlock(&s_lock);
}

int bia2_audio_sound_ready(int id) {
  if (!valid_id(id))
    return 0;
  s_sound_ready[id] = (s_sound_ready[id] + 1) % 3;
  return s_sound_ready[id];
}

void bia2_audio_play_sound(int id, float volume, float pitch) {
  (void)pitch;
  if (!valid_id(id) || !s_pool_ready)
    return;
  if (!s_samples[id].loaded)
    sample_load(id);
  if (!s_samples[id].loaded)
    return;
  mutexLock(&s_lock);
  if (s_sfx_voice[id] >= 0)
    voice_release(s_sfx_voice[id]);
  s_sfx_voice[id] = voice_start_sample(id, volume);
  mutexUnlock(&s_lock);
}

void bia2_audio_pause_sound(int id) { (void)id; }
void bia2_audio_resume_sound(int id) { (void)id; }

void bia2_audio_stop_sound(int id) {
  if (!valid_id(id) || !s_pool_ready)
    return;
  mutexLock(&s_lock);
  if (s_sfx_voice[id] >= 0)
    voice_release(s_sfx_voice[id]);
  mutexUnlock(&s_lock);
}

void bia2_audio_set_volume(float volume) { (void)volume; }

void bia2_audio_set_pitch(int id, int instance, float rate) {
  (void)instance;
  if (!valid_id(id) || !s_pool_ready)
    return;
  if (rate < 0.5f) rate = 0.5f;
  if (rate > 2.0f) rate = 2.0f;
  mutexLock(&s_lock);
  if (s_sfx_voice[id] >= 0)
    s_voices[s_sfx_voice[id]].rate_mul = rate;
  mutexUnlock(&s_lock);
}

int bia2_audio_is_sound_playing(int id) {
  if (!valid_id(id) || !s_pool_ready || !s_samples[id].loaded)
    return 0;
  mutexLock(&s_lock);
  const int v = s_sfx_voice[id];
  const int playing =
      v >= 0 && s_voices[v].active &&
      now_ms() <= s_voices[v].start_ms +
                     (uint64_t)(s_samples[id].duration_ms > 0 ? s_samples[id].duration_ms : 0);
  mutexUnlock(&s_lock);
  return playing;
}

static void stop_all_sfx_locked(void) {
  for (int i = 0; i < BIA2_NUM_SOUNDS; i++)
    if (s_sfx_voice[i] >= 0)
      voice_release(s_sfx_voice[i]);
}

void bia2_audio_stop_all_sfx(void) {
  if (!s_pool_ready)
    return;
  mutexLock(&s_lock);
  stop_all_sfx_locked();
  mutexUnlock(&s_lock);
}

void bia2_audio_destroy_pool(void) {
  if (!s_pool_ready)
    return;
  mutexLock(&s_lock);
  stop_all_sfx_locked();
  for (int i = 0; i < BIA2_NUM_SOUNDS; i++)
    if (s_samples[i].loaded)
      sample_free_locked(i);
  s_pool_ready = 0;
  mutexUnlock(&s_lock);
  debugPrintf("[audio] sound pool destroyed\n");
}

void bia2_audio_init_pool(void) {
  if (s_pool_ready)
    return;
  s_pool_ready = 1;
  debugPrintf("[audio] sound pool ready\n");
}

void bia2_audio_play_sound_async(int id, float volume) {
  if (!valid_id(id))
    return;
  mutexLock(&s_lock);
  if (s_async_voice >= 0)
    voice_release(s_async_voice);
  s_async_voice = voice_start_stream(id, volume, 0);
  mutexUnlock(&s_lock);
}

void bia2_audio_stop_voice(void) {
  mutexLock(&s_lock);
  if (s_async_voice >= 0)
    voice_release(s_async_voice);
  mutexUnlock(&s_lock);
}

int bia2_audio_voice_duration(int id) {
  if (!valid_id(id))
    return -1;
  return s_samples[id].duration_ms;
}

static int music_playable(int state) {
  return state == MS_PREPARED || state == MS_PLAYING || state == MS_PAUSED ||
         state == MS_COMPLETED;
}

static void music_stop_locked(int id) {
  Music *m = &s_music[id];
  if (m->voice >= 0)
    voice_release(m->voice);
  m->state = MS_STOPPED;
}

void bia2_audio_load_music(int id) {
  if (!valid_id(id))
    return;
  mutexLock(&s_lock);
  Music *m = &s_music[id];
  if (m->state == MS_NONE || m->state == MS_RELEASED || m->state == MS_STOPPED)
    m->state = MS_PREPARED;
  mutexUnlock(&s_lock);
}

void bia2_audio_unload_music(int id) {
  if (!valid_id(id))
    return;
  mutexLock(&s_lock);
  if (s_music[id].voice >= 0)
    voice_release(s_music[id].voice);
  s_music[id].state = MS_RELEASED;
  mutexUnlock(&s_lock);
}

int bia2_audio_is_music_loaded(int id) {
  if (!valid_id(id))
    return -1;
  const int st = s_music[id].state;
  return (st != MS_NONE && st != MS_RELEASED && st != MS_PREPARING && st != MS_STOPPED)
             ? 0
             : -1;
}

static void music_play_locked(int id, float vol, int loop) {
  Music *m = &s_music[id];
  if (m->state == MS_NONE || m->state == MS_RELEASED || m->state == MS_STOPPED)
    m->state = MS_PREPARED;
  if (!music_playable(m->state))
    return;
  m->volume = vol;
  m->loop = loop;
  if (m->state == MS_PAUSED && m->voice >= 0) {
    s_voices[m->voice].paused = 0;
  } else if (m->state == MS_PLAYING && m->voice >= 0) {
    /* start() on a playing player keeps playing */
  } else {
    if (m->voice >= 0)
      voice_release(m->voice);
    m->voice = voice_start_stream(id, vol, loop);
    if (m->voice < 0)
      return;
  }
  s_voices[m->voice].volume = vol;
  s_voices[m->voice].loop = loop;
  m->state = MS_PLAYING;
}

void bia2_audio_play_music(int id, float volume, int loop) {
  if (!valid_id(id) || !s_pool_ready)
    return;
  mutexLock(&s_lock);
  music_play_locked(id, volume, loop > 0);
  mutexUnlock(&s_lock);
}

void bia2_audio_pause_music(int id) {
  if (!valid_id(id))
    return;
  mutexLock(&s_lock);
  Music *m = &s_music[id];
  if (m->state == MS_PLAYING || m->state == MS_PAUSED) {
    if (m->voice >= 0)
      s_voices[m->voice].paused = 1;
    m->state = MS_PAUSED;
  }
  mutexUnlock(&s_lock);
}

void bia2_audio_resume_music(int id, float volume) {
  if (!valid_id(id) || !s_pool_ready)
    return;
  mutexLock(&s_lock);
  if (s_music[id].state == MS_PAUSED)
    music_play_locked(id, volume, s_music[id].loop);
  mutexUnlock(&s_lock);
}

void bia2_audio_resume_all_music(float volume) {
  if (!s_pool_ready)
    return;
  mutexLock(&s_lock);
  for (int i = BIA2_NUM_SOUNDS - 1; i >= 0; i--) {
    const int st = s_music[i].state;
    if (st == MS_PAUSED || st == MS_PLAYING)
      music_play_locked(i, volume, s_music[i].loop);
  }
  mutexUnlock(&s_lock);
}

void bia2_audio_stop_music(int id) {
  if (!valid_id(id))
    return;
  mutexLock(&s_lock);
  if (music_playable(s_music[id].state))
    music_stop_locked(id);
  mutexUnlock(&s_lock);
}

void bia2_audio_stop_all_music(void) {
  mutexLock(&s_lock);
  for (int i = 0; i < BIA2_NUM_SOUNDS; i++)
    if (music_playable(s_music[i].state))
      music_stop_locked(i);
  mutexUnlock(&s_lock);
}

void bia2_audio_stop_all_sounds(void) {
  mutexLock(&s_lock);
  if (s_pool_ready)
    stop_all_sfx_locked();
  for (int i = 0; i < BIA2_NUM_SOUNDS; i++)
    if (music_playable(s_music[i].state))
      music_stop_locked(i);
  mutexUnlock(&s_lock);
}

void bia2_audio_set_volume_music(float volume) {
  mutexLock(&s_lock);
  for (int i = 0; i < BIA2_NUM_SOUNDS; i++) {
    if (s_music[i].state == MS_NONE || s_music[i].state == MS_RELEASED)
      continue;
    s_music[i].volume = volume;
    if (s_music[i].voice >= 0)
      s_voices[s_music[i].voice].volume = volume;
  }
  mutexUnlock(&s_lock);
}

void bia2_audio_reset_sound(int id) {
  if (!valid_id(id))
    return;
  mutexLock(&s_lock);
  Music *m = &s_music[id];
  if (music_playable(m->state) && m->voice >= 0) {
    Voice *voice = &s_voices[m->voice];
    if (voice->vorbis)
      stb_vorbis_seek_start(voice->vorbis);
    voice->stream_frames = 0;
    voice->pos = 0;
  }
  mutexUnlock(&s_lock);
}

int bia2_audio_is_media_playing(int id) {
  if (!valid_id(id))
    return 0;
  mutexLock(&s_lock);
  Music *m = &s_music[id];
  const int playing = m->state == MS_PLAYING && m->voice >= 0 && !s_voices[m->voice].paused;
  mutexUnlock(&s_lock);
  return playing;
}

void bia2_audio_update(void) {}

void bia2_audio_resume(void) { s_pool_ready = 1; }








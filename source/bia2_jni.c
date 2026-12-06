/* bia2_jni.c -- the Java layer libbia2.so talks to.
 *
 * The engine exports its natives by name and, inside them, asks its JNIEnv
 * for a fixed set of static methods on BIA2, GLMediaPlayer and GLResLoader.
 * The runtime's JNI is table-driven: each entry below answers one of those
 * lookups. A NULL signature matches whatever signature the engine passes, so
 * only the names have to be exact.
 *
 * The set is the one the PS Vita port read out of the 1.0.4 pseudo-C (exactly
 * what BIA2_nativeInit / GLMediaPlayer_nativeInit / GLResLoader_nativeInit
 * fetch, and nothing else). MIT.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <switch.h>

#include "bia2.h"
#include "bia2_audio.h"
#include "dcr_path.h"
#include "dcr_setup.h"
#include "jni.h"
#include "rt_applet.h"
#include "rt_boot.h"
#include "util.h"

#define PKG "com/gameloft/android/GAND/GloftBia2/bia2/"

static int iarg(const jvalue *a, int n) { return a[n].i; }
static float farg(const jvalue *a, int n) { return a[n].f; }
static const char *sarg(const jvalue *a, int n) { return jni_utf(a[n].l); }

static jvalue byte_array(const void *data, int len) {
  if (len < 0)
    return jv_l(NULL);
  JObj *arr = jni_array('B', len);
  if (!arr)
    return jv_l(NULL);
  if (len > 0 && data)
    memcpy(arr->a.data, data, (size_t)len);
  return jv_l(arr);
}

/* ---------------------------------------------------------------- BIA2 */
static jvalue h_send_background(JObj *self, const jvalue *a, const JMethod *m) {
  (void)self, (void)a, (void)m;
  debugPrintf("[jni] BIA2.sendAppToBackground\n");
  return jv_none();
}

static jvalue h_exit(JObj *self, const jvalue *a, const JMethod *m) {
  (void)self, (void)a, (void)m;
  debugPrintf("[jni] BIA2.Exit -- quitting\n");
  rt_request_exit();
  return jv_none();
}

static jvalue h_wifi(JObj *self, const jvalue *a, const JMethod *m) {
  (void)self, (void)a, (void)m;
  return jv_i(0); /* keeps GLLive/online paths off */
}

static jvalue h_launch_games(JObj *self, const jvalue *a, const JMethod *m) {
  (void)self, (void)a, (void)m;
  debugPrintf("[jni] BIA2.launchGetGames (no market)\n");
  return jv_none();
}

static jvalue h_launch_igp(JObj *self, const jvalue *a, const JMethod *m) {
  debugPrintf("[jni] BIA2.launchIGP(%d) (no IGP activity)\n", iarg(a, 0));
  return jv_none();
}

static jvalue h_host_name(JObj *self, const jvalue *a, const JMethod *m) {
  (void)self, (void)a, (void)m;
  static const char host[] = "NintendoSwitch_Switch";
  return byte_array(host, (int)sizeof host - 1);
}

static jvalue h_open_glive(JObj *self, const jvalue *a, const JMethod *m) {
  debugPrintf("[jni] BIA2.OpenGLive(%d) (no GLLive)\n", iarg(a, 0));
  return jv_none();
}

static jvalue h_trophy(JObj *self, const jvalue *a, const JMethod *m) {
  debugPrintf("[jni] BIA2.NotifyTrophy(%d)\n", iarg(a, 0));
  return jv_none();
}

/* ------------------------------------------------------- GLMediaPlayer */
static jvalue h_update(JObj *self, const jvalue *a, const JMethod *m) {
  (void)self, (void)a, (void)m;
  bia2_audio_update();
  return jv_none();
}

static jvalue h_is_sound_loaded(JObj *self, const jvalue *a, const JMethod *m) {
  (void)self, (void)m;
  return jv_i(bia2_audio_is_sound_loaded(iarg(a, 0)));
}

static jvalue h_is_music_loaded(JObj *self, const jvalue *a, const JMethod *m) {
  (void)self, (void)m;
  return jv_i(bia2_audio_is_music_loaded(iarg(a, 0)));
}

static jvalue h_unload_sound(JObj *self, const jvalue *a, const JMethod *m) {
  (void)self, (void)m;
  bia2_audio_unload_sound(iarg(a, 0));
  return jv_none();
}

static jvalue h_unload_music(JObj *self, const jvalue *a, const JMethod *m) {
  (void)self, (void)m;
  bia2_audio_unload_music(iarg(a, 0));
  return jv_none();
}

static jvalue h_load_sound(JObj *self, const jvalue *a, const JMethod *m) {
  (void)self, (void)m;
  bia2_audio_load_sound(iarg(a, 0));
  return jv_none();
}

static jvalue h_load_music(JObj *self, const jvalue *a, const JMethod *m) {
  (void)self, (void)m;
  bia2_audio_load_music(iarg(a, 0));
  return jv_none();
}

static jvalue h_sound_ready(JObj *self, const jvalue *a, const JMethod *m) {
  (void)self, (void)m;
  return jv_i(bia2_audio_sound_ready(iarg(a, 0)));
}

static jvalue h_register_sound(JObj *self, const jvalue *a, const JMethod *m) {
  (void)self, (void)m;
  (void)a;
  return jv_none();
}

static jvalue h_play_sound(JObj *self, const jvalue *a, const JMethod *m) {
  (void)self, (void)m;
  bia2_audio_play_sound(iarg(a, 0), farg(a, 1), farg(a, 2));
  return jv_none();
}

static jvalue h_play_sound_async(JObj *self, const jvalue *a, const JMethod *m) {
  (void)self, (void)m;
  bia2_audio_play_sound_async(iarg(a, 0), farg(a, 1));
  return jv_none();
}

static jvalue h_play_music(JObj *self, const jvalue *a, const JMethod *m) {
  (void)self, (void)m;
  bia2_audio_play_music(iarg(a, 0), farg(a, 1), iarg(a, 2));
  return jv_none();
}

static jvalue h_pause_sound(JObj *self, const jvalue *a, const JMethod *m) {
  (void)self, (void)m;
  bia2_audio_pause_sound(iarg(a, 0));
  return jv_none();
}

static jvalue h_pause_music(JObj *self, const jvalue *a, const JMethod *m) {
  (void)self, (void)m;
  bia2_audio_pause_music(iarg(a, 0));
  return jv_none();
}

static jvalue h_resume_sound(JObj *self, const jvalue *a, const JMethod *m) {
  (void)self, (void)m;
  bia2_audio_resume_sound(iarg(a, 0));
  return jv_none();
}

static jvalue h_resume_music(JObj *self, const jvalue *a, const JMethod *m) {
  (void)self, (void)m;
  bia2_audio_resume_music(iarg(a, 0), farg(a, 1));
  return jv_none();
}

static jvalue h_resume_all_music(JObj *self, const jvalue *a, const JMethod *m) {
  (void)self, (void)m;
  bia2_audio_resume_all_music(farg(a, 0));
  return jv_none();
}

static jvalue h_stop_sound(JObj *self, const jvalue *a, const JMethod *m) {
  (void)self, (void)m;
  bia2_audio_stop_sound(iarg(a, 0));
  return jv_none();
}

static jvalue h_stop_music(JObj *self, const jvalue *a, const JMethod *m) {
  (void)self, (void)m;
  bia2_audio_stop_music(iarg(a, 0));
  return jv_none();
}

static jvalue h_set_volume(JObj *self, const jvalue *a, const JMethod *m) {
  (void)self, (void)m;
  bia2_audio_set_volume(farg(a, 0));
  return jv_none();
}

static jvalue h_set_volume_music(JObj *self, const jvalue *a, const JMethod *m) {
  (void)self, (void)m;
  bia2_audio_set_volume_music(farg(a, 0));
  return jv_none();
}

static jvalue h_reset_sound(JObj *self, const jvalue *a, const JMethod *m) {
  (void)self, (void)m;
  bia2_audio_reset_sound(iarg(a, 0));
  return jv_none();
}

static jvalue h_set_pitch(JObj *self, const jvalue *a, const JMethod *m) {
  (void)self, (void)m;
  bia2_audio_set_pitch(iarg(a, 0), iarg(a, 1), farg(a, 2));
  return jv_none();
}

static jvalue h_stop_all_sounds(JObj *self, const jvalue *a, const JMethod *m) {
  (void)self, (void)a, (void)m;
  bia2_audio_stop_all_sounds();
  return jv_none();
}

static jvalue h_stop_all_sfx(JObj *self, const jvalue *a, const JMethod *m) {
  (void)self, (void)a, (void)m;
  bia2_audio_stop_all_sfx();
  return jv_none();
}

static jvalue h_stop_all_music(JObj *self, const jvalue *a, const JMethod *m) {
  (void)self, (void)a, (void)m;
  bia2_audio_stop_all_music();
  return jv_none();
}

static jvalue h_destroy_pool(JObj *self, const jvalue *a, const JMethod *m) {
  (void)self, (void)a, (void)m;
  bia2_audio_destroy_pool();
  return jv_none();
}

static jvalue h_init_pool(JObj *self, const jvalue *a, const JMethod *m) {
  (void)self, (void)a, (void)m;
  bia2_audio_init_pool();
  return jv_none();
}

static jvalue h_load_movie(JObj *self, const jvalue *a, const JMethod *m) {
  (void)self, (void)m;
  const char *name = sarg(a, 0);
  debugPrintf("[jni] GLMediaPlayer.loadMovie(%s): video skipped\n", name ? name : "(null)");
  return jv_none();
}

static jvalue h_is_media_playing(JObj *self, const jvalue *a, const JMethod *m) {
  (void)self, (void)m;
  return jv_i(bia2_audio_is_media_playing(iarg(a, 0)));
}

static jvalue h_is_sound_playing(JObj *self, const jvalue *a, const JMethod *m) {
  (void)self, (void)m;
  return jv_z(bia2_audio_is_sound_playing(iarg(a, 0)));
}

static jvalue h_stop_voice(JObj *self, const jvalue *a, const JMethod *m) {
  (void)self, (void)a, (void)m;
  bia2_audio_stop_voice();
  return jv_none();
}

static jvalue h_voice_duration(JObj *self, const jvalue *a, const JMethod *m) {
  (void)self, (void)m;
  return jv_i(bia2_audio_voice_duration(iarg(a, 0)));
}

static jvalue h_resume(JObj *self, const jvalue *a, const JMethod *m) {
  (void)self, (void)a, (void)m;
  bia2_audio_resume();
  return jv_none();
}

/* --------------------------------------------------------- GLResLoader */
static const char *resource_path(const char *name, char *out, size_t cap) {
  char android[DCR_PATH_MAX];
  if (!name)
    return NULL;
  while (name[0] == '.' && name[1] == '/')
    name += 2;
  if (name[0] == '/')
    snprintf(android, sizeof android, "%s", name);
  else
    snprintf(android, sizeof android, "/sdcard/gameloft/games/bia2/%s", name);
  const char *p = dcr_translate_path(android, out, cap);
  if (p != out)
    snprintf(out, cap, "%s", p);
  return out;
}

/* The engine's GLResLoader is mostly a file reader, but a few names it may
 * ask for are APK resources (data.txt, infoversion.txt, raw_000.ogg), which
 * the setup extracted into <root>/res/raw/. */
static FILE *open_resource(const char *name, char *path, size_t cap) {
  const char *clean = name;
  while (clean && clean[0] == '.' && clean[1] == '/')
    clean += 2;
  if (!resource_path(name, path, cap))
    return NULL;
  FILE *f = fopen(path, "rb");
  if (!f && clean) {
    char raw[DCR_PATH_MAX];
    snprintf(raw, sizeof raw, "%s/res/raw/%s", dcr_game_root(), clean);
    f = fopen(raw, "rb");
    if (f)
      snprintf(path, cap, "%s", raw);
  }
  return f;
}

static uint8_t *read_file(const char *path, size_t *len) {
  FILE *f = fopen(path, "rb");
  if (!f)
    return NULL;
  fseek(f, 0, SEEK_END);
  long n = ftell(f);
  fseek(f, 0, SEEK_SET);
  if (n < 0) {
    fclose(f);
    return NULL;
  }
  uint8_t *buf = malloc((size_t)n > 0 ? (size_t)n : 1);
  if (buf && n > 0 && fread(buf, 1, (size_t)n, f) != (size_t)n) {
    free(buf);
    buf = NULL;
  }
  fclose(f);
  if (buf)
    *len = (size_t)n;
  return buf;
}

static jvalue h_res_full(JObj *self, const jvalue *a, const JMethod *m) {
  (void)self, (void)m;
  char path[DCR_PATH_MAX];
  if (!resource_path(sarg(a, 0), path, sizeof path))
    return jv_l(NULL);
  FILE *f = open_resource(sarg(a, 0), path, sizeof path);
  if (!f)
    return jv_l(NULL);
  fclose(f);
  size_t len = 0;
  uint8_t *data = read_file(path, &len);
  if (!data)
    return jv_l(NULL);
  jvalue r = byte_array(data, (int)len);
  free(data);
  return r;
}

static jvalue h_res_bytes(JObj *self, const jvalue *a, const JMethod *m) {
  (void)self, (void)m;
  char path[DCR_PATH_MAX];
  if (!resource_path(sarg(a, 0), path, sizeof path))
    return jv_l(NULL);
  const int off = iarg(a, 1), want = iarg(a, 2);
  if (want < 0)
    return jv_l(NULL);
  FILE *f = open_resource(sarg(a, 0), path, sizeof path);
  if (!f)
    return jv_l(NULL);
  if (off > 0)
    fseek(f, off, SEEK_SET);
  uint8_t *buf = calloc(1, (size_t)want > 0 ? (size_t)want : 1);
  const int got = buf ? (int)fread(buf, 1, (size_t)want, f) : 0;
  fclose(f);
  jvalue r = byte_array(buf, got);
  free(buf);
  return r;
}

static jvalue h_res_length(JObj *self, const jvalue *a, const JMethod *m) {
  (void)self, (void)m;
  char path[DCR_PATH_MAX];
  if (!resource_path(sarg(a, 0), path, sizeof path))
    return jv_i(0);
  FILE *f = open_resource(sarg(a, 0), path, sizeof path);
  if (!f)
    return jv_i(0);
  fseek(f, 0, SEEK_END);
  const long n = ftell(f);
  fclose(f);
  return jv_i(n > 0 ? (jint)n : 0);
}

/* GLResLoader.openRawResource(R.raw.raw_000 + i): the port extracts
 * res/raw/ out of the APK at setup (bia2_setup_extract_raw). */
static void raw_path(int i, char *out, size_t cap) {
  snprintf(out, cap, "%s/res/raw/raw_%03d.ogg", dcr_game_root(), i);
}

static jvalue h_sound_raw(JObj *self, const jvalue *a, const JMethod *m) {
  (void)self, (void)m;
  char path[DCR_PATH_MAX];
  raw_path(iarg(a, 0), path, sizeof path);
  size_t len = 0;
  uint8_t *data = read_file(path, &len);
  if (!data)
    return jv_l(NULL);
  jvalue r = byte_array(data, (int)len);
  free(data);
  return r;
}

static jvalue h_sound_raw_length(JObj *self, const jvalue *a, const JMethod *m) {
  (void)self, (void)m;
  char path[DCR_PATH_MAX];
  raw_path(iarg(a, 0), path, sizeof path);
  FILE *f = fopen(path, "rb");
  if (!f)
    return jv_i(0);
  fseek(f, 0, SEEK_END);
  const long n = ftell(f);
  fclose(f);
  return jv_i(n > 0 ? (jint)n : 0);
}

/* ------------------------------------------------------------- tables */
const JMethodDef jni_method_defs[] = {
    {PKG "BIA2", "sendAppToBackground", NULL, h_send_background},
    {PKG "BIA2", "Exit", NULL, h_exit},
    {PKG "BIA2", "IsWifiEnabled", NULL, h_wifi},
    {PKG "BIA2", "launchGetGames", NULL, h_launch_games},
    {PKG "BIA2", "launchIGP", NULL, h_launch_igp},
    {PKG "BIA2", "getHostName", NULL, h_host_name},
    {PKG "BIA2", "OpenGLive", NULL, h_open_glive},
    {PKG "BIA2", "NotifyTrophy", NULL, h_trophy},

    {PKG "GLMediaPlayer", "update", NULL, h_update},
    {PKG "GLMediaPlayer", "isSoundLoaded", NULL, h_is_sound_loaded},
    {PKG "GLMediaPlayer", "isMusicLoaded", NULL, h_is_music_loaded},
    {PKG "GLMediaPlayer", "unloadSound", NULL, h_unload_sound},
    {PKG "GLMediaPlayer", "unloadMusic", NULL, h_unload_music},
    {PKG "GLMediaPlayer", "loadSound", NULL, h_load_sound},
    {PKG "GLMediaPlayer", "loadMusic", NULL, h_load_music},
    {PKG "GLMediaPlayer", "getSoundReady", NULL, h_sound_ready},
    {PKG "GLMediaPlayer", "registerSoundFile", NULL, h_register_sound},
    {PKG "GLMediaPlayer", "playSound", NULL, h_play_sound},
    {PKG "GLMediaPlayer", "playSoundAsync", NULL, h_play_sound_async},
    {PKG "GLMediaPlayer", "playMusic", NULL, h_play_music},
    {PKG "GLMediaPlayer", "pauseSound", NULL, h_pause_sound},
    {PKG "GLMediaPlayer", "pauseMusic", NULL, h_pause_music},
    {PKG "GLMediaPlayer", "resumeSound", NULL, h_resume_sound},
    {PKG "GLMediaPlayer", "resumeMusic", NULL, h_resume_music},
    {PKG "GLMediaPlayer", "resumeAllMusic", NULL, h_resume_all_music},
    {PKG "GLMediaPlayer", "stopSound", NULL, h_stop_sound},
    {PKG "GLMediaPlayer", "stopMusic", NULL, h_stop_music},
    {PKG "GLMediaPlayer", "setVolume", NULL, h_set_volume},
    {PKG "GLMediaPlayer", "setVolumeMusic", NULL, h_set_volume_music},
    {PKG "GLMediaPlayer", "resetSound", NULL, h_reset_sound},
    {PKG "GLMediaPlayer", "setPitch", NULL, h_set_pitch},
    {PKG "GLMediaPlayer", "stopAllSounds", NULL, h_stop_all_sounds},
    {PKG "GLMediaPlayer", "stopAllSFX", NULL, h_stop_all_sfx},
    {PKG "GLMediaPlayer", "stopAllMusic", NULL, h_stop_all_music},
    {PKG "GLMediaPlayer", "destroySoundPool", NULL, h_destroy_pool},
    {PKG "GLMediaPlayer", "initSoundPoolArray", NULL, h_init_pool},
    {PKG "GLMediaPlayer", "loadMovie", NULL, h_load_movie},
    {PKG "GLMediaPlayer", "isMediaPlaying", NULL, h_is_media_playing},
    {PKG "GLMediaPlayer", "isSoundPlaying", NULL, h_is_sound_playing},
    {PKG "GLMediaPlayer", "stopVoice", NULL, h_stop_voice},
    {PKG "GLMediaPlayer", "getVoiceDuration", NULL, h_voice_duration},
    {PKG "GLMediaPlayer", "resume", NULL, h_resume},

    {PKG "GLResLoader", "getResourceFull", NULL, h_res_full},
    {PKG "GLResLoader", "getResourceBytes", NULL, h_res_bytes},
    {PKG "GLResLoader", "getResourceLength", NULL, h_res_length},
    {PKG "GLResLoader", "getSoundRaw", NULL, h_sound_raw},
    {PKG "GLResLoader", "getResourceLengthSoundRaw", NULL, h_sound_raw_length},

    {NULL, NULL, NULL, NULL},
};

const JFieldDef jni_field_defs[] = {
    {NULL, NULL, NULL, 0, NULL},
};

/* The engine only calls static methods on the three classes above; no
 * inheritance is involved. */
const char *const jni_class_supers[][2] = {
    {NULL, NULL},
};

/* No classes.txt fallback is needed: the runtime writes classes.txt out of the
 * APK, and the engine calls methods on class objects the port handed it. */
const char *const jni_missing_classes[] = {
    NULL,
};



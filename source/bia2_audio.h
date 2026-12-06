/* bia2_audio.h -- GLMediaPlayer (SoundPool + MediaPlayer + GLAsyncPlayer)
 * answered by a 48 kHz stereo mixer on the runtime's audout pump. MIT. */
#ifndef BIA2_AUDIO_H
#define BIA2_AUDIO_H
#include <stdint.h>

#define BIA2_NUM_SOUNDS 0x547

void bia2_audio_init(void);
void bia2_audio_shutdown(void);
void bia2_audio_frame(void);

/* SoundPool side */
int bia2_audio_is_sound_loaded(int id);
void bia2_audio_load_sound(int id);
void bia2_audio_unload_sound(int id);
int bia2_audio_sound_ready(int id);
void bia2_audio_play_sound(int id, float volume, float pitch);
void bia2_audio_pause_sound(int id);
void bia2_audio_resume_sound(int id);
void bia2_audio_stop_sound(int id);
void bia2_audio_set_volume(float volume);
void bia2_audio_set_pitch(int id, int instance, float rate);
int bia2_audio_is_sound_playing(int id);
void bia2_audio_stop_all_sfx(void);
void bia2_audio_destroy_pool(void);
void bia2_audio_init_pool(void);

/* GLAsyncPlayer (voice) */
void bia2_audio_play_sound_async(int id, float volume);
void bia2_audio_stop_voice(void);
int bia2_audio_voice_duration(int id);

/* MediaPlayer side (music) */
void bia2_audio_load_music(int id);
void bia2_audio_unload_music(int id);
int bia2_audio_is_music_loaded(int id);
void bia2_audio_play_music(int id, float volume, int loop);
void bia2_audio_pause_music(int id);
void bia2_audio_resume_music(int id, float volume);
void bia2_audio_resume_all_music(float volume);
void bia2_audio_stop_music(int id);
void bia2_audio_stop_all_music(void);
void bia2_audio_stop_all_sounds(void);
void bia2_audio_set_volume_music(float volume);
void bia2_audio_reset_sound(int id);
int bia2_audio_is_media_playing(int id);
void bia2_audio_update(void);
void bia2_audio_resume(void);

#endif

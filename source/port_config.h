/* port_config.h -- Brothers in Arms 2: Global Front HD (1.0.4) for Switch.
 *
 * MACROS ONLY: exc32.S includes this through rt_settings.h.
 *
 * The copy this port runs is the paid HD release
 *   com.gameloft.android.GAND.GloftBia2.bia2   1.0.4
 * whose APK carries lib/armeabi-v7a/libbia2.so, 6999263 bytes. The engine
 * is Gameloft's GLXPlayer (2010), GLES 1.1 fixed function + OES framebuffer,
 * and reads its cache from /sdcard/gameloft/games/bia2 (lower case).
 * MIT.
 */
#ifndef PORT_CONFIG_H
#define PORT_CONFIG_H

#define PORT_TITLE   "Brothers in Arms 2 Global Front"
#define PORT_NAME    "bia2_nx"

#define PORT_PACKAGE "com.gameloft.android.GAND.GloftBia2.bia2"

/* The engine library, as the APK's lib/armeabi-v7a entry is named. */
#define BIA2_LIB       "libbia2.so"
#define BIA2_VERSION   "1.0.4"
#define BIA2_LIB_SIZE  6999263UL

/* <shared storage>/gameloft/... -> <game folder>/gameloft/... */
#define RT_PATH_SD_SUBDIRS "gameloft"
/* The engine creates BIA2.data and friends next to its data, so the folders
 * exist before the first run. It uses the lower-case name. */
#define RT_PATH_EXTRA_DIRS "gameloft", "gameloft/games", "gameloft/games/bia2"

/* The Java namespace the engine exports its six entry points under. */
#define BIA2_PFX "Java_com_gameloft_android_GAND_GloftBia2_bia2_"

/* What the engine is told its external files directory is. It hard-codes
 * /sdcard/gameloft/games/bia2, so this only feeds the Java-side helpers. */
#define BIA2_SD_PATH "/sdcard/gameloft/games/bia2/"

/* Any APK that carries the engine library is the game's, whatever it is
 * called; the manifest package is checked by the runtime. */
#define PORT_APK_ROLES                                                                 \
  {.what = "the game",                                                                 \
   .name = "Brothers In Arms 2.apk",                                                   \
   .need = (const char *const[]){"lib/armeabi-v7a/libbia2.so", NULL},                 \
   .package = "com.gameloft.android.GAND.GloftBia2.bia2",                             \
   .flags = RT_APK_PACKAGE_PREFIX | RT_APK_PACKAGE_BONUS}

/* Audio is answered through the engine's own Java calls (GLMediaPlayer),
 * not through OpenSL ES. */
#define RT_OPENSLES 0

/* The scheduler self-test spins three priority-59 threads; on Eden the thread
 * pool is small and they starve the port of threads (0xD401). It is a
 * diagnostic, not something the game needs. */
#define RT_SCHED_SELFTEST 0

/* The engine's static initializers and its GLXPlayer are happy with the
 * runtime default 32 MiB mapping window; its image is ~6.6 MiB. */
#define PORT_SO_REGION_BYTES (16u * 1024 * 1024)

#endif /* PORT_CONFIG_H */


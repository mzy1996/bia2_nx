/* bia2_atc.h -- Adreno ATC decode. MIT. */
#ifndef BIA2_ATC_H
#define BIA2_ATC_H
#include <stddef.h>
#include <stdint.h>

/* kind: 0 = ATC_RGB, 1 = explicit alpha, 2 = interpolated alpha.
 * dst is w*h RGBA8. 0 on success, -1 when the source is too small. */
int bia2_atc_decode(const uint8_t *src, size_t src_len, int w, int h, int kind, uint8_t *dst);

/* The same blocks re-fitted to S3TC: kind 0 -> DXT1 (8 bytes a block),
 * kind 1 -> DXT3, kind 2 -> DXT5 (16 bytes a block). dst holds the same
 * number of bytes as the source blocks. */
int bia2_atc_to_dxt(const uint8_t *src, size_t src_len, int w, int h, int kind, uint8_t *dst);

#endif


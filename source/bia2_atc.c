/* bia2_atc.c -- Adreno ATC texture blocks decoded to RGBA8.
 *
 * The 1.0.4 data set was built for an Adreno 220 (ATC). A Switch GPU has no
 * ATC, so glCompressedTexImage2D is intercepted (bia2_gl_oes.c), the blocks
 * are decoded here and uploaded uncompressed.
 *
 * Block layout, from the N.O.V.A. 2 port's decoder (same Gameloft tool chain;
 * checked against MetalSyntax's Vita ATC decoder): the first endpoint is
 * RGB555 with bit 15 as a mode flag, the second RGB565, and the RGBA variants
 * put the ALPHA block first and the colour block second.
 *
 * kind: 0 = ATC_RGB (8 bytes), 1 = explicit alpha, 2 = interpolated alpha.
 * MIT.
 */
#include <stdint.h>
#include <stddef.h>
#include <string.h>

#include "bia2_atc.h"

static inline uint8_t expand5(uint32_t v) { return (uint8_t)((v << 3) | (v >> 2)); }
static inline uint8_t expand6(uint32_t v) { return (uint8_t)((v << 2) | (v >> 4)); }

static void atc_colour(const uint8_t *blk, uint8_t px[16][3]) {
  const uint32_t c0 = (uint32_t)blk[0] | ((uint32_t)blk[1] << 8);
  const uint32_t c1 = (uint32_t)blk[2] | ((uint32_t)blk[3] << 8);
  const uint32_t idx = (uint32_t)blk[4] | ((uint32_t)blk[5] << 8) | ((uint32_t)blk[6] << 16) |
                       ((uint32_t)blk[7] << 24);

  const int e0[3] = {expand5((c0 >> 10) & 0x1F), expand5((c0 >> 5) & 0x1F), expand5(c0 & 0x1F)};
  const int e1[3] = {expand5((c1 >> 11) & 0x1F), expand6((c1 >> 5) & 0x3F), expand5(c1 & 0x1F)};

  int pal[4][3];
  for (int ch = 0; ch < 3; ch++) {
    if (c0 & 0x8000u) {
      const int v = e0[ch] - e1[ch] / 4;
      pal[0][ch] = 0;
      pal[1][ch] = v < 0 ? 0 : v;
      pal[2][ch] = e0[ch];
      pal[3][ch] = e1[ch];
    } else {
      pal[0][ch] = e0[ch];
      pal[1][ch] = (5 * e0[ch] + 3 * e1[ch]) / 8;
      pal[2][ch] = (3 * e0[ch] + 5 * e1[ch]) / 8;
      pal[3][ch] = e1[ch];
    }
  }
  for (int i = 0; i < 16; i++) {
    const int k = (int)((idx >> (2 * i)) & 3u);
    px[i][0] = (uint8_t)pal[k][0];
    px[i][1] = (uint8_t)pal[k][1];
    px[i][2] = (uint8_t)pal[k][2];
  }
}

static void atc_alpha_explicit(const uint8_t *blk, uint8_t a[16]) {
  for (int i = 0; i < 16; i++) {
    const uint8_t byte = blk[i >> 1];
    const int nib = (i & 1) ? (byte >> 4) : (byte & 0xF);
    a[i] = (uint8_t)((nib << 4) | nib);
  }
}

static void atc_alpha_interp(const uint8_t *blk, uint8_t a[16]) {
  const int a0 = blk[0], a1 = blk[1];
  uint8_t pal[8];
  pal[0] = (uint8_t)a0;
  pal[1] = (uint8_t)a1;
  if (a0 > a1) {
    for (int k = 0; k < 6; k++)
      pal[2 + k] = (uint8_t)(((6 - k) * a0 + (1 + k) * a1) / 7);
  } else {
    for (int k = 0; k < 4; k++)
      pal[2 + k] = (uint8_t)(((4 - k) * a0 + (1 + k) * a1) / 5);
    pal[6] = 0;
    pal[7] = 255;
  }
  uint64_t bits = 0;
  for (int i = 0; i < 6; i++)
    bits |= (uint64_t)blk[2 + i] << (8 * i);
  for (int i = 0; i < 16; i++)
    a[i] = pal[(int)((bits >> (3 * i)) & 7u)];
}

int bia2_atc_decode(const uint8_t *src, size_t src_len, int w, int h, int kind, uint8_t *dst) {
  if (!src || !dst || w <= 0 || h <= 0 || kind < 0 || kind > 2)
    return -1;
  const int bw = (w + 3) / 4, bh = (h + 3) / 4;
  const size_t block = kind == 0 ? 8u : 16u;
  if (src_len < (size_t)bw * (size_t)bh * block)
    return -1;
  const uint8_t *s = src;
  for (int by = 0; by < bh; by++) {
    for (int bx = 0; bx < bw; bx++) {
      uint8_t px[16][3];
      uint8_t al[16];
      if (kind == 0) {
        atc_colour(s, px);
        for (int i = 0; i < 16; i++)
          al[i] = 255;
      } else {
        atc_colour(s + 8, px);
        if (kind == 1)
          atc_alpha_explicit(s, al);
        else
          atc_alpha_interp(s, al);
      }
      for (int i = 0; i < 16; i++) {
        const int x = bx * 4 + (i & 3), y = by * 4 + (i >> 2);
        if (x >= w || y >= h)
          continue;
        uint8_t *d = dst + ((size_t)y * (size_t)w + (size_t)x) * 4u;
        d[0] = px[i][0];
        d[1] = px[i][1];
        d[2] = px[i][2];
        d[3] = al[i];
      }
      s += block;
    }
  }
  return 0;
}

/* ---------------------------------------------------------- ATC -> DXT
 * ATC and S3TC share the block layout, so each block becomes one DXT block:
 * RGB -> DXT1, explicit alpha -> DXT3 (its alpha half is DXT3's, byte for
 * byte), interpolated alpha -> DXT5. The colour block is re-fitted to the DXT
 * palette. From the PS Vita port's reimpl/atc.c. */

static inline uint16_t pack565(const uint8_t *c) {
  return (uint16_t)(((c[0] >> 3) << 11) | ((c[1] >> 2) << 5) | (c[2] >> 3));
}

static inline void unpack565(uint16_t v, int *c) {
  c[0] = expand5((v >> 11) & 0x1F);
  c[1] = expand6((v >> 5) & 0x3F);
  c[2] = expand5(v & 0x1F);
}

static inline int dist2(const int *a, const uint8_t *b) {
  const int dr = a[0] - b[0], dg = a[1] - b[1], db = a[2] - b[2];
  return dr * dr * 3 + dg * dg * 4 + db * db * 2;
}

static void atc_to_dxt_colour(const uint8_t *b, uint8_t *out) {
  uint8_t rgb[16][3];
  atc_colour(b, rgb);

  const uint32_t c0 = (uint32_t)b[0] | ((uint32_t)b[1] << 8);
  uint16_t e0, e1;
  if (!(c0 & 0x8000u)) {
    e0 = (uint16_t)(((c0 & 0x7FE0u) << 1) | ((c0 >> 4) & 0x20u) | (c0 & 0x1Fu));
    e1 = (uint16_t)(b[2] | (b[3] << 8));
  } else {
    int best = -1, bi = 0, bj = 0;
    for (int i = 0; i < 16; i++)
      for (int j = i + 1; j < 16; j++) {
        const int c[3] = {rgb[i][0], rgb[i][1], rgb[i][2]};
        const int d = dist2(c, rgb[j]);
        if (d > best) {
          best = d;
          bi = i;
          bj = j;
        }
      }
    e0 = pack565(rgb[bi]);
    e1 = pack565(rgb[bj]);
  }
  if (e0 < e1) {
    const uint16_t t = e0;
    e0 = e1;
    e1 = t;
  }

  uint32_t idx = 0;
  if (e0 != e1) {
    int p0[3], p1[3], pal[4][3];
    unpack565(e0, p0);
    unpack565(e1, p1);
    for (int ch = 0; ch < 3; ch++) {
      pal[0][ch] = p0[ch];
      pal[1][ch] = p1[ch];
      pal[2][ch] = (2 * p0[ch] + p1[ch]) / 3;
      pal[3][ch] = (p0[ch] + 2 * p1[ch]) / 3;
    }
    for (int i = 0; i < 16; i++) {
      int bk = 0, bd = dist2(pal[0], rgb[i]);
      for (int k = 1; k < 4; k++) {
        const int d = dist2(pal[k], rgb[i]);
        if (d < bd) {
          bd = d;
          bk = k;
        }
      }
      idx |= (uint32_t)bk << (2 * i);
    }
  }
  out[0] = (uint8_t)(e0 & 0xFF);
  out[1] = (uint8_t)(e0 >> 8);
  out[2] = (uint8_t)(e1 & 0xFF);
  out[3] = (uint8_t)(e1 >> 8);
  out[4] = (uint8_t)(idx & 0xFF);
  out[5] = (uint8_t)((idx >> 8) & 0xFF);
  out[6] = (uint8_t)((idx >> 16) & 0xFF);
  out[7] = (uint8_t)(idx >> 24);
}

int bia2_atc_to_dxt(const uint8_t *src, size_t src_len, int w, int h, int kind, uint8_t *dst) {
  if (!src || !dst || w <= 0 || h <= 0 || kind < 0 || kind > 2)
    return -1;
  const int bw = (w + 3) / 4, bh = (h + 3) / 4;
  const size_t block = kind == 0 ? 8u : 16u;
  const size_t need = (size_t)bw * (size_t)bh * block;
  if (src_len < need)
    return -1;
  for (int n = bw * bh; n > 0; n--, src += block, dst += block) {
    if (kind == 0) {
      atc_to_dxt_colour(src, dst);
    } else {
      memcpy(dst, src, 8); /* the alpha half is DXT3/DXT5's */
      atc_to_dxt_colour(src + 8, dst + 8);
    }
  }
  return 0;
}


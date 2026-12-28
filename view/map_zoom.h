/* Optional framing of the iPhone's map on the driver display. The marker, roads
 * and labels are all pixels of the same NV12 picture. Keep the top edge and
 * the horizontal centre fixed, with the same scale on both axes. */
#pragma once
#include "util.h"

/* Average four independent 8-bit channels without a carry between them. */
static inline u32 map_half(u32 a, u32 b)
{
  return (a & b) + (((a ^ b) >> 1) & 0x7f7f7f7fu);
}

/* row_colours (convert.c) takes multiples of 16. Only convert the part we use.
 * The temporary row is private to the driver display's drawing thread. */
static void zoom_row(u32 *out, const u8 *y, const u8 *uv, int row, int zoom)
{
  static u32 line[480];
  y += row * 640;
  uv += (row / 2) * 640;
  if (zoom == 1) {
    /* 480 x 288 -> 640 x 384. Three samples give four. */
    row_colours(line, y + 80, uv + 80, 480);
    for (int i = 0; i < 480; i += 3, out += 4) {
      out[0] = line[i];
      out[1] = map_half(line[i], line[i + 1]);
      out[2] = map_half(line[i + 1], line[i + 2]);
      out[3] = line[i + 2];
    }
  } else {
    /* 428 x 256 -> 642 x 384. Omit one output pixel on each side. */
    row_colours(line, y + 96, uv + 96, 448);
    const u32 *src = line + 10;
    for (int x = 0; x < 639; x += 3, src += 2) {
      out[x] = map_half(src[0], src[1]);
      out[x + 1] = src[1];
      out[x + 2] = src[2];
    }
    out[639] = map_half(src[0], src[1]);
  }
}

/* False selects the original renderer for every other picture or layout.
 * Interpolate in the existing output buffer. No full-frame allocation. */
static int zoom_map(u32 *out, int width, int height, int top,
                    const u8 *y, const u8 *uv, int w, int h, int zoom)
{
  if ((zoom != 1 && zoom != 2) || !y || !uv || w != 640 || h != 384 ||
      width != 640 || height != 480 || top < 0 || top > height - 384) return 0;
  for (int i = 0; i < top * width; i++) out[i] = 0xff000000u;
  for (int i = (top + 384) * width; i < height * width; i++) out[i] = 0xff000000u;
  int step = zoom == 1 ? 4 : 3;
  for (int j = 0, k = 0; j < 384; j += step, k += step - 1) {
    u32 *a = out + (top + j) * width, *b = a + width, *c = b + width;
    zoom_row(a, y, uv, k, zoom);
    if (zoom == 1) {
      u32 *d = c + width;
      zoom_row(b, y, uv, k + 1, zoom);
      zoom_row(d, y, uv, k + 2, zoom);
      for (int x = 0; x < width; x++) {
        c[x] = map_half(b[x], d[x]);
        b[x] = map_half(a[x], b[x]);
      }
    } else {
      zoom_row(c, y, uv, k + 1, zoom);
      for (int x = 0; x < width; x++) b[x] = map_half(a[x], c[x]);
    }
  }
  return 1;
}

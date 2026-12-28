/* Native map placement and the optional parked display check. Coordinates
 * here belong to the output plane. They do not describe the DIM's mask. */
#pragma once
#include "map_view.h"

/* The usual 480-row plane leaves room for 40 rows above the map. When a
 * plane starts lower on the output, that margin can push the last rows
 * past the active scan. Spend only the margin needed to fit all 440 rows.
 * With no possible fit, keep the original framing and the turn card. */
static inline int map_output_top(int plane_h, int out_h, int dest_y, int rows)
{
  int top = plane_h / 12;
  if (rows != MAP_FULL_H || dest_y < 0 || out_h <= dest_y) return top;
  int room = out_h - dest_y;
  if (room > plane_h) room = plane_h;
  return room >= rows && room - rows < top ? room - rows : top;
}

enum { MAP_CHECK_MS = 10000 };
#define MAP_EDGE_384 0xFF00E8FFu
#define MAP_EDGE_440 0xFF40FF60u

static inline int map_check_active(u32 start, u32 now)
{
  return start && now - start < MAP_CHECK_MS;
}

/* Small 3x5 digits at 3x scale, just above the line whose last pixel
 * denotes the labelled row. Only draw inside our 640-wide map. */
static inline void map_edge_line(u32 *pixels, int height, int end, u32 ink, int value)
{
  /* One octal digit per row, most significant row first. */
  static const u16 digits[10] = { [0] = 075557, [3] = 071717, [4] = 055711, [8] = 075757 };
  if (end > height || end < 24) return;
  for (int j = 0; j < 23; j++) {
    u32 *row = pixels + (end - 23 + j) * MAP_W + MAP_W / 2;
    if (j >= 19) {
      for (int x = -96; x < 96; x++) row[x] = ink;
    } else {
      for (int x = -22; x <= 22; x++) row[x] = 0xFF101820u;
      if (j < 2 || j >= 17) continue;
      for (int d = 0, n = value; d < 3; d++, n /= 10) {
        int bits = digits[n % 10] >> (3 * (4 - (j - 2) / 3));
        for (int x = 0; x < 9; x++)
          if (bits & (4 >> (x / 3))) row[8 - 12 * d + x] = ink;
      }
    }
  }
}

static inline void map_mark_edges(u32 *pixels, int height, int top)
{
  /* A reference at the very first row and a tick every eight rows
   * between the cyan and green lines. No map pixels are resampled. */
  for (int i = 0; i < 4 && top + i < height; i++)
    for (int x = -96; x < 96; x++) pixels[(top + i) * MAP_W + MAP_W / 2 + x] = 0xFFFFAD20u;
  for (int i = MAP_H + 8; i < MAP_FULL_H && top + i <= height; i += 8) {
    u32 *p = pixels + (top + i - 1) * MAP_W + MAP_W / 2;
    for (int x = 70; x < 96; x++)
      p[x] = p[-x] = p[x - MAP_W] = p[-x - MAP_W] = 0xFFFFFFFFu;
  }
  map_edge_line(pixels, height, top + MAP_H, MAP_EDGE_384, MAP_H);
  map_edge_line(pixels, height, top + MAP_FULL_H, MAP_EDGE_440, MAP_FULL_H);
}

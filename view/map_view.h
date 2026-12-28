/* The phone renders both the roads and the marker. Request real extra rows
 * for map-only mode and select a native-resolution window from the result. */
#pragma once
#include "util.h"

enum { MAP_W = 640, MAP_H = 384, MAP_TALL = 576 };
enum { VIEW_ORIGINAL, VIEW_AHEAD, VIEW_MORE, MAP_VIEWS };
typedef struct { int height, high_mm, fps; } map_size;

static inline map_size map_request(int map_only, int view)
{
  /* Keep the original 115 mm width and the same pixel pitch (103.5 mm
   * rounded to whole mm). Limit nominal pixels per second to 640x384x30. */
  if (map_only && (view == VIEW_AHEAD || view == VIEW_MORE))
    return (map_size){ MAP_TALL, 104, 20 };
  return (map_size){ MAP_H, 69, 30 };
}

/* The input is packed NV12. Changing the origin by an even row count keeps
 * the Y and UV planes aligned. Never infer extra rows from a requested size.
 * Return -1 for a layout that must stay untouched. */
static inline int map_window(const u8 **y, const u8 **uv, int w, int *h, int view)
{
  if (!*y || !*uv || w != MAP_W || *h != MAP_TALL) return -1;
  /* Ahead suits a marker near 55% (317 - 32 = 285). More ahead suits a
   * centred marker (288 - 0 = 288). Original centres the window immediately. */
  int top = view == VIEW_MORE ? 0 : view == VIEW_AHEAD ? 32 : (MAP_TALL - MAP_H) / 2;
  *y += top * MAP_W;
  *uv += (top / 2) * MAP_W;
  *h = MAP_H;
  return top;
}

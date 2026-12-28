/* The phone renders roads, the marker and any directions together. All
 * viewports keep the original 640 columns and 384 unscaled rows. */
#pragma once
#include "util.h"

enum { KIND_ALL, KIND_MAP, KIND_TURNS, KINDS };
enum { MAP_W = 640, MAP_H = 384, MAP_CARD_AHEAD = 448, MAP_CARD_MORE = 480, MAP_TALL = 576 };
enum { VIEW_ORIGINAL, VIEW_AHEAD, VIEW_MORE, MAP_VIEWS };
typedef struct { int height, high_mm, fps, safe_y, safe_h; } map_size;

static inline int map_has_view(int kind)
{
  return kind == KIND_MAP || kind == KIND_ALL;
}

static inline map_size map_request(int kind, int view)
{
  /* Retain the 115 mm width and pixel pitch, with at most 384 * 30 rows/s.
   * Combined layouts use the first 384 rows. Keep the entire safe rectangle
   * above row 368, with at least 328 rows for a top-aligned turn card.
   * Vary the canvas itself so we never have to cut into the top of a card. */
  const map_size normal = { MAP_H, 69, 30, 16, 352 };
  const map_size map = { MAP_TALL, 104, 20, 16, 544 };
  const map_size ahead = { MAP_CARD_AHEAD, 81, 25, 32, 336 };
  const map_size more = { MAP_CARD_MORE, 86, 24, 40, 328 };
  if (!map_has_view(kind) || (view != VIEW_AHEAD && view != VIEW_MORE)) return normal;
  if (kind == KIND_MAP) return map;
  return view == VIEW_AHEAD ? ahead : more;
}

static inline int map_extended(int rows)
{
  return rows == MAP_TALL || rows == MAP_CARD_AHEAD || rows == MAP_CARD_MORE;
}

/* The old canvas can persist until Sensus recreates the display. Do not
 * apply a map-only crop to a card, or a card crop to a map-only stream. */
static inline int map_layout_matches(int kind, int rows)
{
  if (rows == MAP_TALL) return kind == KIND_MAP;
  if (rows == MAP_CARD_AHEAD || rows == MAP_CARD_MORE) return kind == KIND_ALL;
  return rows == MAP_H;
}

/* The input is packed NV12. Changing the origin by an even row count keeps
 * the Y and UV planes aligned. Never infer extra rows from a requested size.
 * Return -1 for a layout that must stay untouched. */
static inline int map_window(const u8 **y, const u8 **uv, int w, int *h, int kind, int view)
{
  if (!*y || !*uv || w != MAP_W || !map_extended(*h) || !map_layout_matches(kind, *h)) return -1;
  int top = 0;
  if (kind == KIND_MAP)
    top = view == VIEW_MORE ? 0 : view == VIEW_AHEAD ? 32 : (MAP_TALL - MAP_H) / 2;
  *y += top * MAP_W;
  *uv += (top / 2) * MAP_W;
  *h = MAP_H;
  return top;
}

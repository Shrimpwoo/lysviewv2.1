/* The phone renders roads, the marker and any directions together. Keep all
 * 640 columns. Full height takes 56 extra source rows. Placement on the
 * output plane is separate from the source crop (map_output.h). */
#pragma once
#include "util.h"

enum { KIND_ALL, KIND_MAP, KIND_TURNS, KINDS };
enum { MAP_W = 640, MAP_H = 384, MAP_FULL_H = 440, MAP_PADDED = 448,
       MAP_OLD_CARD = 480, MAP_TALL = 576, MAP_GUIDANCE = 704 };
enum { MAP_CARD_MARGIN = 16, MAP_GUIDANCE_END = 520 };
enum { VIEW_ORIGINAL, VIEW_AHEAD, VIEW_MORE, MAP_VIEWS };
typedef struct { int height, high_mm, fps, safe_y, safe_h; } map_size;

static inline int map_has_view(int kind)
{
  return kind == KIND_MAP || kind == KIND_ALL;
}

/* Keep the 2.1.5 framing. The phone draws both the card and the marker
 * into the same picture, so moving the whole crop moves both of them. */
static inline int map_guidance_first(int view, int full)
{
  if (full) return view == VIEW_MORE ? 112 : view == VIEW_AHEAD ? 134 : 168;
  return view == VIEW_MORE ? 152 : view == VIEW_AHEAD ? 176 : 192;
}

/* 2.1.5 advertised the Original/off margin for every view. Earlier
 * 704-row profiles (y=96) used a different lower edge and clipped the pin. */
static inline int map_guidance_valid(int y)
{
  return y == 208 || y == 192 || y == 168 || y == 150 || y == 128;
}

static inline map_size map_request(int kind, int view, int full)
{
  /* Width stays 115 mm. Keep the same nominal pixel density and limit the
   * decoded rows per second to the original 384 * 30. */
  const map_size normal = { MAP_H, 69, 30, 16, 352 };
  const map_size padded = { MAP_PADDED, 81, 25, 48, 352 };
  const map_size map = { MAP_TALL, 104, 20, 16, 544 };
  /* Anchor the top-aligned card to the selected window. Keep the lower
   * edge at row 520, since the phone also places the marker in this area. */
  int card_y = map_guidance_first(view, full) + MAP_CARD_MARGIN;
  const map_size guidance = { MAP_GUIDANCE, 127, 16, card_y, MAP_GUIDANCE_END - card_y };
  if (!map_has_view(kind)) return normal;
  if (view == VIEW_ORIGINAL) return full ? padded : normal;
  if (view != VIEW_AHEAD && view != VIEW_MORE) return normal;
  return kind == KIND_MAP ? map : guidance;
}

static inline int map_extended(int rows)
{
  return rows == MAP_TALL || rows == MAP_GUIDANCE || rows == MAP_PADDED || rows == MAP_OLD_CARD;
}

/* The old canvas can persist until Sensus recreates the display. Do not
 * apply a map-only crop to a card, or a card crop to a map-only stream. */
static inline int map_layout_matches(int kind, int rows)
{
  if (rows == MAP_TALL) return kind == KIND_MAP;
  if (rows == MAP_GUIDANCE || rows == MAP_OLD_CARD) return kind == KIND_ALL;
  if (rows == MAP_PADDED) return map_has_view(kind);
  return rows == MAP_H;
}

static inline int map_output_rows(int kind, int rows, int full)
{
  if (!map_layout_matches(kind, rows)) return 0;
  return full && map_has_view(kind) && rows >= MAP_FULL_H ? MAP_FULL_H : MAP_H;
}

static inline int map_first_row(int rows, int visible, int view)
{
  if (rows == MAP_GUIDANCE) return map_guidance_first(view, visible == MAP_FULL_H);
  if (rows == MAP_TALL) {
    /* A lower anchor in the map-only stream can clip at the 2.1.4
     * offsets (32/0). Leave room for the whole marker at both heights. */
    if (visible == MAP_FULL_H)
      return view == VIEW_MORE ? 64 : view == VIEW_AHEAD ? 86 : 136;
    return view == VIEW_MORE ? 100 : view == VIEW_AHEAD ? 128 : 160;
  }
  /* Original requests the next whole 16-row block for a 440-row window.
   * A 2.1.3 card stream can still be present until a full restart. */
  if (rows == MAP_PADDED && view == VIEW_ORIGINAL) return (rows - visible) / 2;
  return 0;
}

/* The input is packed NV12. Changing the origin by an even row count keeps
 * the Y and UV planes aligned. Never infer extra rows from a requested size.
 * Return -1 for a layout that must stay untouched. */
static inline int map_window(const u8 **y, const u8 **uv, int w, int *h, int kind, int view, int full, int guidance_y)
{
  if (!*y || !*uv || w != MAP_W || !map_extended(*h)) return -1;
  int visible = map_output_rows(kind, *h, full);
  if (!visible) return -1;
  int top = map_first_row(*h, visible, view);
  if (*h == MAP_GUIDANCE) {
    /* The phone retains the advertised area until Sensus recreates the
     * display. Never crop through that card when changing view or height. */
    if (!map_guidance_valid(guidance_y)) return -1;
    if (top > guidance_y - MAP_CARD_MARGIN) top = guidance_y - MAP_CARD_MARGIN;
  }
  if (top < 0 || (top & 1) || top + visible > *h) return -1;
  *y += top * MAP_W;
  *uv += (top / 2) * MAP_W;
  *h = visible;
  return top;
}

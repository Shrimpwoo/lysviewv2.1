/* Build on a PC with view/h264.c. Synthetic NV12 input, no vehicle needed. */
#include "../view/map_view.h"
#include "../view/h264.h"

#define CHECK(c) do { if (!(c)) return __LINE__; } while (0)
static u8 pixels[MAP_W * MAP_TALL * 3 / 2];
static const u8 *const chroma = pixels + MAP_W * MAP_TALL;

static int window(int view, int first, int marker, int target)
{
  const u8 *y = pixels, *uv = chroma;
  int h = MAP_TALL;
  CHECK(map_window(&y, &uv, MAP_W, &h, KIND_MAP, view) == first);
  CHECK(h == 384 && y == pixels + first * MAP_W && uv == chroma + first / 2 * MAP_W);
  /* Every source pixel, including both outside columns, appears unscaled. */
  for (int i = 0; i < MAP_W * h; i++) CHECK(y[i] == pixels[first * MAP_W + i]);
  for (int i = 0; i < MAP_W * h / 2; i++) CHECK(uv[i] == chroma[first / 2 * MAP_W + i]);
  CHECK(y + target * MAP_W + 320 == pixels + marker * MAP_W + 320);
  /* An intersection above the centred view is newly visible in both forward views. */
  if (view != VIEW_ORIGINAL) CHECK(y + (64 - first) * MAP_W == pixels + 64 * MAP_W);
  else CHECK(first > 64);
  return 0;
}

static int card_window(int view, int expected_h, const u8 *sps, u32 bytes)
{
  h264_sps s;
  CHECK(h264_read_sps(&s, sps, bytes) && s.width == MAP_W && s.height == expected_h);
  map_size size = map_request(KIND_ALL, view);
  CHECK(size.height == expected_h && size.safe_h >= 328 && size.safe_y >= 16);
  CHECK(size.safe_y + size.safe_h <= MAP_H - 16);
  CHECK(map_layout_matches(KIND_ALL, s.height));
  CHECK(!map_layout_matches(KIND_TURNS, s.height));
  CHECK(!map_layout_matches(KIND_MAP, s.height));
  /* Simulate a card beginning near the top edge and a marker close to the
   * bottom of the advertised safe area. Keep the top row even during a
   * pending view change. The UV plane begins AFTER the entire coded Y plane. */
  const u8 *base_uv = pixels + MAP_W * s.height;
  for (int pending = VIEW_ORIGINAL; pending < MAP_VIEWS; pending++) {
    for (int kind = 0; kind < KINDS; kind++) {
      int h = s.height;
      const u8 *y = pixels, *uv = base_uv;
      int top = map_window(&y, &uv, MAP_W, &h, kind, pending);
      CHECK(y == pixels && uv == base_uv);
      if (kind != KIND_ALL) {
        CHECK(top == -1 && h == expected_h);
        continue;
      }
      CHECK(top == 0 && h == MAP_H);
      CHECK(y + MAP_W * h <= base_uv);
      CHECK(uv + MAP_W * h / 2 <= base_uv + MAP_W * s.height / 2);
      for (int j = 16; j < size.safe_y + 100; j++)
        CHECK(y + j * MAP_W + 96 == pixels + j * MAP_W + 96);
      int marker = size.safe_y + size.safe_h - 24;
      CHECK(marker + 23 < h && y + marker * MAP_W + 320 == pixels + marker * MAP_W + 320);
    }
  }
  return 0;
}

int main(void)
{
  /* Baseline-profile sequence parameter sets at all four requested sizes. */
  const u8 standard[] = { 0x67, 0x42, 0, 0x1e, 0xf4, 5, 1, 0x8c, 0x80 };
  const u8 ahead[] = { 0x67, 0x42, 0, 0x1e, 0xf4, 5, 1, 0xcc, 0x80 };
  const u8 more[] = { 0x67, 0x42, 0, 0x1e, 0xf4, 5, 1, 0xec, 0x80 };
  const u8 tall[] = { 0x67, 0x42, 0, 0x1e, 0xf4, 5, 0, 0x93, 0x20 };
  h264_sps s;
  CHECK(h264_read_sps(&s, standard, sizeof standard) && s.width == MAP_W && s.height == MAP_H);
  const u8 *y = pixels, *uv = chroma;
  CHECK(map_window(&y, &uv, s.width, &s.height, KIND_MAP, VIEW_MORE) == -1);
  CHECK(map_window(&y, &uv, s.width, &s.height, KIND_ALL, VIEW_AHEAD) == -1);
  CHECK(y == pixels && uv == chroma && s.height == 384);
  CHECK(h264_read_sps(&s, tall, sizeof tall) && s.width == MAP_W && s.height == MAP_TALL);
  CHECK(map_window(&y, &uv, 624, &s.height, KIND_MAP, VIEW_AHEAD) == -1);
  CHECK(map_window(&y, &uv, MAP_W, &s.height, KIND_ALL, VIEW_MORE) == -1);
  CHECK(map_window(&y, &uv, MAP_W, &s.height, KIND_TURNS, VIEW_ORIGINAL) == -1);
  CHECK(y == pixels && uv == chroma && s.height == 576);
  for (int kind = -1; kind <= KINDS; kind++) for (int view = -1; view <= MAP_VIEWS; view++) {
    map_size size = map_request(kind, view);
    int forward = view == VIEW_AHEAD || view == VIEW_MORE;
    if (kind == KIND_MAP && forward) {
      CHECK(size.height == 576 && size.high_mm == 104 && size.fps == 20);
      CHECK(size.safe_y == 16 && size.safe_h == 544);
    } else if (kind == KIND_ALL && forward) {
      if (view == VIEW_AHEAD) CHECK(size.height == 448 && size.high_mm == 81 && size.fps == 25);
      else CHECK(size.height == 480 && size.high_mm == 86 && size.fps == 24);
    } else {
      CHECK(size.height == 384 && size.high_mm == 69 && size.fps == 30);
      CHECK(size.safe_y == 16 && size.safe_h == 352);
    }
    CHECK(size.height * size.fps <= 384 * 30);
  }
  for (unsigned i = 0; i < sizeof pixels; i++) pixels[i] = (u8)(i + 7 * (i / MAP_W));
  int result = window(VIEW_ORIGINAL, 96, 288, 192);
  if (!result) result = window(VIEW_AHEAD, 32, 317, 285);
  if (!result) result = window(VIEW_MORE, 0, 288, 288);
  if (!result) result = card_window(VIEW_AHEAD, 448, ahead, sizeof ahead);
  if (!result) result = card_window(VIEW_MORE, 480, more, sizeof more);
  return result;
}

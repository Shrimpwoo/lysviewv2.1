/* Build on a PC with view/h264.c. Synthetic NV12 input, no vehicle needed. */
#include "../view/map_view.h"
#include "../view/h264.h"

#define CHECK(c) do { if (!(c)) return __LINE__; } while (0)
static u8 pixels[MAP_W * MAP_GUIDANCE * 3 / 2];

static int requests(void)
{
  for (int kind = -1; kind <= KINDS; kind++) for (int view = -1; view <= MAP_VIEWS; view++) {
    for (int full = 0; full <= 1; full++) {
      map_size size = map_request(kind, view, full);
      int forward = view == VIEW_AHEAD || view == VIEW_MORE;
      if (kind == KIND_ALL && forward) {
        CHECK(size.height == 704 && size.high_mm == 127 && size.fps == 16);
        CHECK(size.safe_y == 96 && size.safe_h == 512);
      } else if (kind == KIND_MAP && forward) {
        CHECK(size.height == 576 && size.high_mm == 104 && size.fps == 20);
        CHECK(size.safe_y == 16 && size.safe_h == 544);
      } else if ((kind == KIND_MAP || kind == KIND_ALL) && view == VIEW_ORIGINAL && full) {
        CHECK(size.height == 448 && size.high_mm == 81 && size.fps == 25);
        CHECK(size.safe_y == 48 && size.safe_h == 352);
      } else {
        CHECK(size.height == 384 && size.high_mm == 69 && size.fps == 30);
        CHECK(size.safe_y == 16 && size.safe_h == 352);
      }
      CHECK(size.height * size.fps <= 384 * 30);
      CHECK(2 * size.safe_y + size.safe_h == size.height);
    }
  }
  return 0;
}

static int window(int kind, int rows, int view, int full, int expected)
{
  int h = rows;
  const u8 *base_uv = pixels + MAP_W * rows;
  const u8 *y = pixels, *uv = base_uv;
  int first = map_window(&y, &uv, MAP_W, &h, kind, view, full);
  CHECK(first == expected);
  if (first < 0) {
    CHECK(y == pixels && uv == base_uv && h == rows);
    CHECK(map_output_rows(kind, rows, full) == (rows == 384 ? 384 : 0));
    return 0;
  }
  CHECK(h == (full ? 440 : 384) && h == map_output_rows(kind, rows, full));
  CHECK(!(first & 1) && first + h <= rows);
  CHECK(y == pixels + first * MAP_W && uv == base_uv + first / 2 * MAP_W);
  CHECK(y + h * MAP_W <= base_uv && uv + h / 2 * MAP_W <= base_uv + rows / 2 * MAP_W);
  for (int i = 0; i < MAP_W * h; i++) CHECK(y[i] == pixels[first * MAP_W + i]);
  for (int i = 0; i < MAP_W * h / 2; i++) CHECK(uv[i] == base_uv[first / 2 * MAP_W + i]);

  if (rows == 704) {
    /* The card begins at the top of the advertised safe area. Check that
     * it fits even during a switch back to Original on the same stream. */
    CHECK(96 - first >= 16 && 196 - first < h);
    for (int j = 96; j < 196; j++)
      CHECK(y + (j - first) * MAP_W + 96 == pixels + j * MAP_W + 96);
    /* 2.1.3 placed the safe centre at 200 or 204 and always started at
     * zero. A marker at the new safe centre must move with each window. */
    int marker = 352 - first;
    if (view == VIEW_AHEAD) CHECK(4 * marker == 3 * h);
    if (view == VIEW_MORE) CHECK(4 * marker > 3 * h);
    CHECK(marker + 24 < h && y + marker * MAP_W + 320 == pixels + 352 * MAP_W + 320);
  }
  if (rows == 576) {
    if (view == VIEW_ORIGINAL) CHECK(288 - first == h / 2);
    else CHECK(first <= 64 && y + (64 - first) * MAP_W == pixels + 64 * MAP_W);
  }
  return 0;
}

int main(void)
{
  int result = requests();
  if (result) return result;
  for (unsigned i = 0; i < sizeof pixels; i++) pixels[i] = (u8)(i + 7 * (i / MAP_W));
  /* Baseline SPS suffixes, including 2.1.3 streams retained until restart.
   * Expected starting rows for Original, Ahead and More ahead, off and on. */
  const struct { int rows; u8 suffix[3]; int all[2][3], map[2][3]; } cases[] = {
    {384, {1,0x8c,0x80}, {{-1,-1,-1},{-1,-1,-1}}, {{-1,-1,-1},{-1,-1,-1}}},
    {448, {1,0xcc,0x80}, {{32,0,0},{4,0,0}},       {{32,0,0},{4,0,0}}},
    {480, {1,0xec,0x80}, {{0,0,0},{0,0,0}},         {{-1,-1,-1},{-1,-1,-1}}},
    {576, {0,0x93,0x20}, {{-1,-1,-1},{-1,-1,-1}}, {{96,32,0},{68,32,0}}},
    {704, {0,0xb3,0x20}, {{80,64,32},{80,22,0}},   {{-1,-1,-1},{-1,-1,-1}}}
  };
  for (unsigned i = 0; i < sizeof cases / sizeof cases[0]; i++) {
    const u8 *b = cases[i].suffix;
    const u8 sps[] = { 0x67, 0x42, 0, 0x1e, 0xf4, 5, b[0], b[1], b[2] };
    h264_sps s;
    CHECK(h264_read_sps(&s, sps, sizeof sps) && s.width == 640 && s.height == cases[i].rows);
    for (int kind = 0; kind < KINDS; kind++) for (int view = 0; view < MAP_VIEWS; view++) {
      for (int full = 0; full <= 1; full++) {
        int first = kind == KIND_ALL ? cases[i].all[full][view] :
                    kind == KIND_MAP ? cases[i].map[full][view] : -1;
        result = window(kind, s.height, view, full, first);
        if (result) return result;
      }
    }
  }
  const u8 *y = pixels, *uv = pixels + MAP_W * MAP_GUIDANCE;
  int h = MAP_GUIDANCE;
  CHECK(map_window(&y, &uv, 624, &h, KIND_ALL, VIEW_AHEAD, 1) == -1);
  CHECK(y == pixels && uv == pixels + MAP_W * MAP_GUIDANCE && h == MAP_GUIDANCE);
  return window(KIND_ALL, 432, VIEW_AHEAD, 1, -1);
}

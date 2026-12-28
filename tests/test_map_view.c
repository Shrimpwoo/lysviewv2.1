/* Build on a PC with view/h264.c. Synthetic NV12 input, no vehicle needed. */
#include "../view/map_view.h"
#include "../view/map_output.h"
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
        int y = full ? (view == VIEW_MORE ? 128 : 150) : (view == VIEW_MORE ? 168 : 192);
        CHECK(size.safe_y == y && size.safe_y + size.safe_h == 520);
        CHECK(size.safe_h >= 328);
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
      if (size.height != MAP_GUIDANCE) CHECK(2 * size.safe_y + size.safe_h == size.height);
    }
  }
  return 0;
}

static int window(int kind, int rows, int view, int full, int expected)
{
  int h = rows;
  const u8 *base_uv = pixels + MAP_W * rows;
  const u8 *y = pixels, *uv = base_uv;
  map_size request = map_request(kind, view, full);
  /* Original can inherit the old 2.1.5 stream until a restart. */
  int card_y = rows == MAP_GUIDANCE && view == VIEW_ORIGINAL ? 208 : request.safe_y;
  int first = map_window(&y, &uv, MAP_W, &h, kind, view, full, card_y);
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

  if (rows == MAP_GUIDANCE || rows == MAP_TALL) {
    /* The 2.1.5 photos suggest row 372 on a 704-row input. Exercise
     * nearby anchors as well, since the phone controls their location. */
    int source = rows == MAP_GUIDANCE ? 372 : 416;
    int marker = source - first;
    if (rows == MAP_TALL) {
      if (view == VIEW_ORIGINAL) CHECK(4 * marker < 3 * h);
      if (view == VIEW_AHEAD) CHECK(4 * marker == 3 * h);
      if (view == VIEW_MORE) CHECK(4 * marker > 3 * h);
    }
    CHECK(y + marker * MAP_W + 320 == pixels + source * MAP_W + 320);
    for (int centre = source - 24; centre <= source + 24; centre++) {
      CHECK(centre - first - 28 >= 0 && centre - first + 28 < h);
    }
    CHECK(rows / 2 - first >= 28 && rows / 2 - first + 28 < h);
    if (rows == MAP_GUIDANCE) {
      CHECK(card_y - first >= 16 && first + h - 520 >= 16);
      if (view != VIEW_ORIGINAL) CHECK(card_y - first == 16);
      if (view == VIEW_MORE && full) {
        CHECK(208 - first == 96 && card_y == 128);
        CHECK(marker == 260 && marker + 28 < 384);
      }
      for (int j = card_y; j < 520; j++)
        CHECK(y + (j - first) * MAP_W + 96 == pixels + j * MAP_W + 96);
    }
  }
  return 0;
}

/* Simulate retaining each requested profile and switching to each of
 * the six views while a phone-rendered 82-row turn banner is visible. */
static int live_card(void)
{
  const int starts[] = { 128, 150, 168, 192, 208 };
  for (unsigned i = 0; i < sizeof starts / sizeof *starts; i++) {
    int card = starts[i] + 4; /* observed small inset inside the phone's safe area */
    const u8 *chroma = pixels + MAP_W * MAP_GUIDANCE;
    for (int view = VIEW_ORIGINAL; view <= VIEW_MORE; view++) for (int full = 0; full <= 1; full++) {
      int h = MAP_GUIDANCE;
      const u8 *y = pixels, *uv = chroma;
      int top = map_window(&y, &uv, MAP_W, &h, KIND_ALL, view, full, starts[i]);
      CHECK(top >= 0 && !(top & 1) && top + h <= MAP_GUIDANCE);
      CHECK(card - top >= 20 && card + 82 < 372 - 24 - 28);
      CHECK(372 + 24 + 28 - top < 384);
      for (int j = 0; j < 82; j++) {
        int row = card + j - top;
        CHECK(row < h && y + row * MAP_W == pixels + (card + j) * MAP_W);
        CHECK(uv + row / 2 * MAP_W == chroma + (card + j) / 2 * MAP_W);
      }
    }
  }
  return 0;
}

static int output(void)
{
  CHECK(map_output_top(480, 480, 0, 440) == 40);
  CHECK(map_output_top(480, 480, 16, 440) == 24);
  CHECK(map_output_top(480, 480, 40, 440) == 0);
  CHECK(map_output_top(448, 480, 32, 440) == 8);
  CHECK(map_output_top(480, 424, 0, 440) == 40);
  CHECK(map_output_top(480, 480, -1, 440) == 40);
  CHECK(map_output_top(480, 480, 16, 384) == 40);
  CHECK(!map_check_active(0, 0));
  CHECK(map_check_active(5, 10004) && !map_check_active(5, 10005));
  CHECK(map_check_active(0xfffffff0u, 8) && !map_check_active(0xfffffff0u, 9984));

  static u32 image[MAP_W * 480 + 2];
  for (int height = 384; height <= 480; height++) {
    int top = map_output_top(height, 480, 0, 440);
    u32 *map = image + 1;
    memset(image, 0, sizeof image);
    map_mark_edges(map, height, top);
    CHECK(!image[0] && !map[height * MAP_W]);
    for (int j = 0; j < height; j++) {
      u32 *row = map + j * MAP_W;
      CHECK(!row[0] && !row[MAP_W - 1]);
      if (j < top || j >= top + 440) CHECK(!row[MAP_W / 2]);
      if (j == top) CHECK(row[MAP_W / 2] == 0xFFFFAD20u);
      if (j == top + 383) CHECK(row[MAP_W / 2] == MAP_EDGE_384);
      if (j == top + 439) CHECK(row[MAP_W / 2] == MAP_EDGE_440);
      if (j > top + 383 && j < top + 439 && (j - top + 1) % 8 == 0)
        CHECK(row[MAP_W / 2 + 80] == 0xFFFFFFFFu);
    }
  }
  return 0;
}

int main(void)
{
  int result = requests();
  if (result) return result;
  result = output();
  if (result) return result;
  for (unsigned i = 0; i < sizeof pixels; i++) pixels[i] = (u8)(i + 7 * (i / MAP_W));
  /* Baseline SPS suffixes, including 2.1.3 streams retained until restart.
   * Expected starting rows for Original, Ahead and More ahead, off and on. */
  const struct { int rows; u8 suffix[3]; int all[2][3], map[2][3]; } cases[] = {
    {384, {1,0x8c,0x80}, {{-1,-1,-1},{-1,-1,-1}}, {{-1,-1,-1},{-1,-1,-1}}},
    {448, {1,0xcc,0x80}, {{32,0,0},{4,0,0}},       {{32,0,0},{4,0,0}}},
    {480, {1,0xec,0x80}, {{0,0,0},{0,0,0}},         {{-1,-1,-1},{-1,-1,-1}}},
    {576, {0,0x93,0x20}, {{-1,-1,-1},{-1,-1,-1}}, {{160,128,100},{136,86,64}}},
    {704, {0,0xb3,0x20}, {{192,176,152},{168,134,112}},   {{-1,-1,-1},{-1,-1,-1}}}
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
  result = live_card();
  if (result) return result;
  CHECK(map_window(&y, &uv, 624, &h, KIND_ALL, VIEW_AHEAD, 1, 150) == -1);
  CHECK(map_window(&y, &uv, MAP_W, &h, KIND_ALL, VIEW_MORE, 1, 0) == -1);
  CHECK(map_window(&y, &uv, MAP_W, &h, KIND_ALL, VIEW_MORE, 1, 96) == -1);
  CHECK(map_window(&y, &uv, MAP_W, &h, KIND_ALL, VIEW_MORE, 1, 127) == -1);
  CHECK(map_window(&y, &uv, MAP_W, &h, KIND_ALL, VIEW_MORE, 1, 520) == -1);
  CHECK(y == pixels && uv == pixels + MAP_W * MAP_GUIDANCE && h == MAP_GUIDANCE);
  return window(KIND_ALL, 432, VIEW_AHEAD, 1, -1);
}

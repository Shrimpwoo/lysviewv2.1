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
  CHECK(map_window(&y, &uv, MAP_W, &h, view) == first);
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

int main(void)
{
  /* Baseline-profile sequence parameter sets at 640 x 384 and 640 x 576. */
  const u8 standard[] = { 0x67, 0x42, 0, 0x1e, 0xf4, 5, 1, 0x8c, 0x80 };
  const u8 tall[] = { 0x67, 0x42, 0, 0x1e, 0xf4, 5, 0, 0x93, 0x20 };
  h264_sps s;
  CHECK(h264_read_sps(&s, standard, sizeof standard) && s.width == MAP_W && s.height == MAP_H);
  const u8 *y = pixels, *uv = chroma;
  CHECK(map_window(&y, &uv, s.width, &s.height, VIEW_MORE) == -1);
  CHECK(y == pixels && uv == chroma && s.height == 384);
  CHECK(h264_read_sps(&s, tall, sizeof tall) && s.width == MAP_W && s.height == MAP_TALL);
  CHECK(map_window(&y, &uv, 624, &s.height, VIEW_AHEAD) == -1);
  CHECK(y == pixels && uv == chroma && s.height == 576);
  for (int only = 0; only <= 1; only++) for (int view = -1; view <= MAP_VIEWS; view++) {
    map_size size = map_request(only, view);
    if (only && (view == VIEW_AHEAD || view == VIEW_MORE)) {
      CHECK(size.height == 576 && size.high_mm == 104 && size.fps == 20);
    } else {
      CHECK(size.height == 384 && size.high_mm == 69 && size.fps == 30);
    }
    CHECK(size.height * size.fps == 384 * 30);
  }
  for (unsigned i = 0; i < sizeof pixels; i++) pixels[i] = (u8)(i + 7 * (i / MAP_W));
  int result = window(VIEW_ORIGINAL, 96, 288, 192);
  if (!result) result = window(VIEW_AHEAD, 32, 317, 285);
  if (!result) result = window(VIEW_MORE, 0, 288, 288);
  return result;
}

/* Host test of the dashboard scaler. Substitute greyscale for the ARM NEON
 * converter, checking its NV12 row, alignment and bounds on every call. */
#include "../view/util.h"

#define CHECK(cond) do { if (!(cond)) return __LINE__; } while (0)
enum { W = 640, H = 384, TOP = 40, PLANE = 480 };
static u8 y[W * H], uv[W * H / 2];
static u32 frame[W * PLANE + 2];
static int rows, bad;

static void row_colours(u32 *out, const u8 *luma, const u8 *chroma, int n)
{
  int offset = (int)(luma - y) - rows * W;
  if (rows >= H || offset < 0 || offset + n > W || (offset | n) % 16 ||
      chroma != uv + rows / 2 * W + offset) { bad = 1; return; }
  for (int x = 0; x < n; x++) out[x] = 0xff000000u | (luma[x] * 0x010101u);
  rows++;
}
#include "../view/map_zoom.h"

static int position(int zoom, int centre, int target)
{
  /* A light marker centred on a vertical road. All other pixels are nonblack. */
  for (int j = 0; j < H; j++) for (int i = 0; i < W; i++) {
    int road = i >= 316 && i < 324;
    y[j * W + i] = road && j >= centre - 6 && j < centre + 6 ? 240 : road ? 128 : 32;
  }
  rows = bad = 0;
  frame[0] = frame[W * PLANE + 1] = 0x12345678;
  CHECK(zoom_map(frame + 1, W, PLANE, TOP, y, uv, W, H, zoom));
  CHECK(!bad && rows == (zoom == 1 ? 288 : 256));
  CHECK(frame[0] == 0x12345678 && frame[W * PLANE + 1] == 0x12345678);
  int first = H, last = -1;
  for (int j = 0; j < PLANE; j++) {
    u32 *line = frame + 1 + j * W;
    for (int i = 0; i < W; i++) {
      if (j < TOP || j >= TOP + H) { CHECK(line[i] == 0xff000000u); continue; }
      CHECK(line[i] >= 0xff202020u && line[i] <= 0xfff0f0f0u);
      CHECK(line[i] == line[W - 1 - i]);
    }
    if (j < TOP || j >= TOP + H) continue;
    CHECK((line[320] & 255) >= 128);
    if ((line[320] & 255) > 184) {
      if (first == H) first = j - TOP;
      last = j - TOP;
    }
  }
  CHECK(last >= first && first + last + 1 == 2 * target);
  return 0;
}

int main(void)
{
  CHECK(map_half(0xff00ff03u, 0xffff0001u) == 0xff7f7f02u);
  frame[0] = 42;
  CHECK(!zoom_map(frame, W, PLANE, TOP, y, uv, W, H, 0));
  CHECK(!zoom_map(frame, W, PLANE, TOP, y, uv, W, H, 3));
  CHECK(!zoom_map(frame, W, PLANE, TOP, 0, uv, W, H, 1));
  CHECK(!zoom_map(frame, W, PLANE, TOP, y, 0, W, H, 2));
  CHECK(!zoom_map(frame, W, PLANE, TOP, y, uv, W - 16, H, 1));
  CHECK(!zoom_map(frame, W, PLANE, TOP, y, uv, W, H - 16, 2));
  CHECK(!zoom_map(frame, W - 1, PLANE, TOP, y, uv, W, H, 1));
  CHECK(!zoom_map(frame, W, PLANE - 1, TOP, y, uv, W, H, 2));
  CHECK(!zoom_map(frame, W, PLANE, -1, y, uv, W, H, 1));
  CHECK(!zoom_map(frame, W, PLANE, PLANE - H + 1, y, uv, W, H, 2));
  CHECK(frame[0] == 42 && !rows && !bad);
  int result = position(2, 192, 288);     /* 50% -> 75% */
  if (!result) result = position(1, 216, 288);  /* 56.25% -> 75% */
  if (!result) result = position(1, 210, 280);
  return result;
}

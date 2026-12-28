// Standalone test, no Qt or head unit required. Exit code 0 means all checks passed.
#include "../view/fps.h"

#define CHECK(condition) do { if (!(condition)) return __LINE__; } while (0)

int main()
{
  CarPlayFps fps;
  int rate = -1;
  fps.restart(100);
  for (int i = 0; i < 60; ++i) {
    fps.drawn(true);
    fps.swapped();
    fps.swapped();  // a repeated callback must not consume the same draw twice
  }
  CHECK(!fps.sample(1099, rate) && rate == -1);
  CHECK(fps.sample(1100, rate) && rate == 60);

  for (int i = 0; i < 60; ++i) {
    fps.drawn(true);
    if (i % 2) fps.drawn(false);  // a redraw replaced a frame that never swapped
    fps.swapped();
  }
  CHECK(fps.sample(2100, rate) && rate == 30);
  for (int i = 0; i < 120; ++i) {
    fps.drawn(false);
    fps.swapped();
  }
  CHECK(fps.sample(3100, rate) && rate == 0);
  for (int i = 0; i < 29; ++i) { fps.drawn(true); fps.swapped(); }
  CHECK(fps.sample(4150, rate) && rate == 28);  // rounded, using the actual 1050 ms
  CHECK(fps.sample(6651, rate) && rate == -1);

  fps.drawn(true);
  fps.swapped();
  fps.restart(0xffffff00u);  // re-entry discards the previous session
  for (int i = 0; i < 120; ++i) { fps.drawn(true); fps.swapped(); }
  CHECK(fps.sample(744, rate) && rate == 120);  // 32-bit clock wrap
  return 0;
}

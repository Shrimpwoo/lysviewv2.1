#pragma once

// Qt delivers afterRendering and frameSwapped directly on the drawing thread.
// Only the cumulative swap count crosses over to the GUI timer.
class CarPlayFps {
  bool pending = false;
  unsigned swaps = 0;
  unsigned since = 0, baseline = 0;
  unsigned total() const { return __atomic_load_n(&swaps, __ATOMIC_RELAXED); }

public:
  void drawn(bool fresh) { pending = fresh; }  // overwrite a draw that never swapped
  void swapped()
  {
    if (!pending) return;
    pending = false;
    __atomic_add_fetch(&swaps, 1u, __ATOMIC_RELAXED);
  }

  // GUI thread. Restart on entry, a change of picture size or a long pause.
  void restart(unsigned now) { since = now; baseline = total(); }
  bool sample(unsigned now, int &rate)
  {
    unsigned elapsed = now - since;             // GetTickCount can wrap
    if (elapsed < 1000) return false;
    unsigned count = total(), delta = count - baseline;
    since = now; baseline = count;
    rate = elapsed > 2500 ? -1 : (int)((delta * 1000u + elapsed / 2) / elapsed);
    return true;
  }
};

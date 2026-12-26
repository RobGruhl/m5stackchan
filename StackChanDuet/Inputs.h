#pragma once

#include <stddef.h>

namespace duet {

// Drawing and hit testing must agree. STOP spans the full bottom 35 rows.
constexpr int screenWidth = 320;
constexpr int screenHeight = 240;
constexpr int stopTop = 205;
// The camera button is the top right corner.
constexpr int mirrorLeft = 236;
constexpr int mirrorBottom = 40;

inline bool fitsScreen(int width, int height) {
  return width == screenWidth && height == screenHeight;
}

enum class ScreenEvent { None, ToggleSleep, Hello, Mirror, Stop };

struct ScreenInput {
  bool wasDown = false;

  ScreenEvent read(bool down, int x, int y) {
    const bool firstTouch = down && !wasDown;
    wasDown = down;
    if (!down) return ScreenEvent::None;
    // A drag into STOP must work even if the finger started somewhere else.
    if (y >= stopTop) return ScreenEvent::Stop;
    if (!firstTouch || x < 0 || x >= screenWidth || y < 0) return ScreenEvent::None;
    if (x >= mirrorLeft && y < mirrorBottom) return ScreenEvent::Mirror;
    return x < screenWidth / 2 ? ScreenEvent::ToggleSleep : ScreenEvent::Hello;
  }
};

enum class TopEvent { None, Tap, Forward, Backward };

struct TopInput {
  bool swiped = false;

  TopEvent read(bool forward, bool backward, bool clicked, bool released) {
    // The BSP reports a swipe while the finger is down. M5Unified can also
    // report a click on release, which would overwrite that swipe with Happy.
    if (forward || backward) {
      swiped = true;
      return forward ? TopEvent::Forward : TopEvent::Backward;
    }
    if (!released && !clicked) return TopEvent::None;
    const bool tap = clicked && !swiped;
    swiped = false;
    return tap ? TopEvent::Tap : TopEvent::None;
  }
};

// Process whole, printable ASCII lines only. A partial or oversized command
// must never turn into a different command when terminated or truncated.
struct CommandLine {
  char text[24] = {};
  size_t size = 0;
  bool discard = false;

  const char* read(int byte) {
    if (byte < 0) return nullptr;
    if (byte == '\r' || byte == '\n') {
      const bool complete = !discard && size != 0;
      text[size] = '\0';
      size = 0;
      discard = false;
      return complete ? text : nullptr;
    }
    if (byte < 32 || byte > 126 || size >= sizeof(text) - 1) discard = true;
    if (!discard) text[size++] = static_cast<char>(byte);
    return nullptr;
  }
};

}  // namespace duet

#pragma once
// Desktop-only stand-ins for the small slice of the BSP used by the sketch.
// Only the host test compiler gets this directory in its include path.
#include <array>
#include <cassert>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <string>

constexpr int TFT_WHITE = 65535;
constexpr int TFT_BLACK = 0;
uint32_t clockMs = 0;
uint32_t millis() { return clockMs; }
void delay(int) {}

struct FakeSerial {
  std::string input, output;
  void begin(int speed) { assert(speed == 115200); }
  int available() { return int(input.size()); }
  int read() {
    char c = input.front();
    input.erase(0, 1);
    return c;
  }
  void println(const char* line) { output.append(line).append("\n"); }
  void printf(const char* format, ...) {
    va_list args;
    va_start(args, format);
    char buf[512];
    std::vsnprintf(buf, sizeof(buf), format, args);
    va_end(args);
    output.append(buf);
  }
} Serial;

struct FakeDisplay {
  int w = 320, h = 240, rotation = -1;
  bool down = false, memoryAvailable = true;
  int16_t x = 0, y = 0;
  std::string labels;
  int width() { return w; }
  int height() { return h; }
  void setRotation(int r) { rotation = r; }
  void fillScreen(int) {}
  void setCursor(int, int) {}
  void print(const char*) {}
  bool getTouch(int16_t* tx, int16_t* ty) {
    *tx = x;
    *ty = y;
    return down;
  }
};

struct M5Canvas {
  FakeDisplay* panel;
  explicit M5Canvas(FakeDisplay* display) : panel(display) {}
  void setColorDepth(int bits) { assert(bits == 16); }
  void* createSprite(int w, int h) {
    assert(w == 320 && h == 240);
    return panel->memoryAvailable ? this : nullptr;
  }
  int color565(int, int, int) { return 0; }
  void fillScreen(int) { panel->labels.clear(); }
  void drawCenterString(const char* s, int, int) { panel->labels += s; }
  void fillRect(int, int, int, int, int) {}
  void setTextColor(int, int) {}
  void setTextSize(int) {}
  void setCursor(int, int) {}
  void printf(const char*, ...) {}
  void pushSprite(int, int) {}
  void drawCircle(int, int, int, int) {}
  void fillCircle(int, int, int, int) {}
  void fillRoundRect(int, int, int, int, int, int) {}
};

struct FakeSensor {
  bool forward = false, back = false, clicked = false, release = false;
  std::array<uint8_t, 3> getIntensities() { return {{1, 2, 0}}; }
  bool wasSwipedForward() { return forward; }
  bool wasSwipedBackward() { return back; }
  bool wasClicked() { return clicked; }
  bool wasReleased() { return release; }
};

struct FakeMotion {
  int yaw = 0, pitch = 450, moves = 0;
  bool moving = false, torque = true;
  void setTorqueEnabled(bool on) { torque = on; }
  int getCurrentXAngle() { return yaw; }
  int getCurrentYAngle() { return pitch; }
  void move(int x, int y, int speed) {
    assert(x == 0 && (y == 450 || y == 500) && speed == 150);
    yaw = x;
    pitch = y;
    ++moves;
  }
  void stop() { moving = false; }
  bool isMoving() { return moving; }
};

struct FakeStackChan {
  bool powered = false;
  int r = 0, g = 0, b = 0;
  FakeDisplay panel;
  FakeSensor TouchSensor;
  FakeMotion Motion;
  FakeDisplay& Display() { return panel; }
  void begin() { powered = true; }
  void update() {}
  void showRgbColor(int red, int green, int blue) { r = red; g = green; b = blue; }
  void setServoPowerEnabled(bool on) { powered = on; }
} M5StackChan;

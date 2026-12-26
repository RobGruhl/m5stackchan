#pragma once
// Desktop-only stand-ins for the small slice of the BSP used by the sketch.
// Only the host test compiler gets this directory in its include path.
#include <array>
#include <cassert>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

constexpr int TFT_WHITE = 65535;
constexpr int TFT_BLACK = 0;
uint32_t clockMs = 0;
uint32_t millis() { return clockMs; }
void delay(int) {}
void* ps_malloc(size_t size) { return std::malloc(size); }

struct FakeSerial {
  std::string input, output;
  size_t rx = 256;
  void setRxBufferSize(size_t size) { rx = size; }
  void begin(int speed) { assert(speed == 115200 && rx >= 2048); }
  int available() { return int(input.size()); }
  int read() {
    const unsigned char c = input.front();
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
  void pushImage(int, int, int w, int h, const uint16_t* pixels) {
    assert(w == 320 && h == 240);
    // Left and right swap. Rows stay in order.
    for (int y = 0; y < h; ++y) {
      for (int x = 0; x < w; ++x) assert(pixels[y * w + x] == uint16_t(y * w + (w - 1 - x)));
    }
    panel->labels = "PICTURE";
  }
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

struct FakeSpeaker {
  int plays = 0, volume = -1, answers = 0;
  size_t samples = 0;
  bool open = true;
  bool begin() { return open = true; }
  void end() { open = playing = false; }
  bool playing = false;
  bool isPlaying() { return playing; }
  void setVolume(uint8_t v) { volume = v; }
  bool playWav(const uint8_t* data, size_t size) {
    // Volume must be set first, and the clip must be a complete WAV.
    assert(volume >= 0 && volume <= 204 && size > 44 && std::memcmp(data, "RIFF", 4) == 0);
    playing = true;
    ++plays;
    return true;
  }
  bool playRaw(const int16_t* data, size_t count, uint32_t rate) {
    assert(open && data && !playing && rate == 16000 && volume >= 0 && volume <= 204);
    samples = count;
    playing = true;
    ++answers;
    return true;
  }
  void stop() { playing = false; }
};
struct FakeMic {
  FakeSpeaker* speaker;
  bool open, works;
  size_t queued;
  bool begin() {
    assert(!speaker->open);  // They share one sound port.
    return open = works;
  }
  void end() { open = false; queued = 0; }
  size_t isRecording() { return queued; }
  bool record(int16_t* data, size_t count, uint32_t rate) {
    assert(open && queued < 2 && rate == 16000 && count == 1600);
    for (size_t i = 0; i < count; ++i) data[i] = 7;  // Catches writes past the memory.
    ++queued;
    return true;
  }
};
struct FakeBus { int getPort() { return 1; } };
struct FakeM5 {
  FakeSpeaker Speaker;
  FakeBus In_I2C;
  FakeMic Mic;
  FakeM5() : Mic{&Speaker, false, true, 0} {}
} M5;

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

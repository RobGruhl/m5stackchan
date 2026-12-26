#include "../StackChanDuet/Inputs.h"

#include <cassert>
#include <cstring>
#include <iostream>

using namespace duet;

void screenTest() {
  assert(fitsScreen(320, 240));
  assert(!fitsScreen(240, 320));
  assert(!fitsScreen(0, 0));
  ScreenInput screen;
  assert(screen.read(false, 0, 239) == ScreenEvent::None);
  assert(screen.read(true, 159, 204) == ScreenEvent::ToggleSleep);
  assert(screen.read(true, 160, 204) == ScreenEvent::None);
  assert(screen.read(true, 160, 205) == ScreenEvent::Stop);
  screen.read(false, 0, 0);
  assert(screen.read(true, 160, 0) == ScreenEvent::Hello);
  // The camera button needs a fresh touch inside its corner.
  assert(screen.read(true, 319, 0) == ScreenEvent::None);
  for (int y = 0; y < stopTop; ++y) {
    for (int x = 160; x < 320; ++x) {
      screen.read(false, 0, 0);
      const bool corner = x >= 236 && y < 40;
      assert(screen.read(true, x, y) == (corner ? ScreenEvent::Mirror : ScreenEvent::Hello));
    }
  }
  assert(screen.read(true, 319, 204) == ScreenEvent::None);
  screen.read(false, 0, 0);
  assert(screen.read(true, -1, 0) == ScreenEvent::None);
  screen.read(false, 0, 0);
  assert(screen.read(true, 320, 0) == ScreenEvent::None);
  for (int y = 205; y < 240; ++y) {
    for (int x = 0; x < 320; ++x) {
      assert(screen.read(true, x, y) == ScreenEvent::Stop);
    }
  }
}

void topTest() {
  TopInput top;
  assert(top.read(false, false, true, true) == TopEvent::Tap);
  assert(top.read(true, false, false, false) == TopEvent::Forward);
  assert(top.read(false, false, false, false) == TopEvent::None);
  assert(top.read(false, false, true, true) == TopEvent::None);
  assert(top.read(false, false, true, true) == TopEvent::Tap);
  assert(top.read(false, true, false, false) == TopEvent::Backward);
  assert(top.read(false, false, true, true) == TopEvent::None);
  // A longer swipe can end without a click. The next tap still counts.
  assert(top.read(false, true, false, false) == TopEvent::Backward);
  assert(top.read(false, false, false, true) == TopEvent::None);
  assert(top.read(false, false, true, true) == TopEvent::Tap);
}

void serialTest() {
  CommandLine command;
  assert(!command.read(-1));
  assert(!command.read('\n'));
  for (const char* p = "status"; *p; ++p) assert(!command.read(*p));
  assert(std::strcmp(command.read('\r'), "status") == 0);
  assert(!command.read('\n'));
  for (const char* p = "arm"; *p; ++p) command.read(*p);
  command.read(0);
  command.read('x');
  assert(!command.read('\n'));
  for (int i = 0; i < 1000; ++i) command.read('x');
  assert(!command.read('\n'));
  for (const char* p = "stop"; *p; ++p) command.read(*p);
  assert(std::strcmp(command.read('\n'), "stop") == 0);
}

int main() {
  screenTest();
  topTest();
  serialTest();
  std::cout << "PASS: landscape, screen boundaries, drag to STOP, swipe releases, serial lines\n";
}

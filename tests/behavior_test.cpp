#include "../StackChanDuet/Behavior.h"

#include <cassert>
#include <cstring>
#include <iostream>

using namespace duet;

void moodTest() {
  Brain brain;
  assert(brain.mood == Mood::Calm);
  for (Mood mood : {Mood::Happy, Mood::Curious, Mood::Hello, Mood::Sleepy}) {
    const uint32_t duration = mood == Mood::Sleepy ? 10000 : 3500;
    for (uint32_t start : {uint32_t(100), uint32_t(UINT32_MAX - 99)}) {
      brain.react(mood, start);
      brain.tick(start + duration - 1);
      assert(brain.mood == mood);
      brain.tick(start + duration);
      assert(brain.mood == Mood::Calm);
    }
  }
  brain.react(Mood::Calm, 0);
  assert(!brain.face(3749).blink);
  assert(brain.face(3750).blink);
  assert(!brain.face(4000).blink);
  brain.react(Mood::Curious, 0);
  assert(brain.face(799).gaze == -7);
  assert(brain.face(800).gaze == 7);

  for (Mood mood : {Mood::Calm, Mood::Happy, Mood::Curious, Mood::Sleepy, Mood::Hello}) {
    brain.react(mood, 0);
    const RGB peak = palette(mood);
    const RGB atPeak = brain.face(800).light;
    assert(peak.r == atPeak.r && peak.g == atPeak.g && peak.b == atPeak.b);
    for (uint32_t t = 0; t < 4000; ++t) {
      const Face face = brain.face(t);
      assert(face.mood == mood && face.bob >= -2 && face.bob <= 2);
      assert(face.light.r <= 45 && face.light.g <= 45 && face.light.b <= 45);
    }
  }
}

void poseTest() {
  Pose p = bounded({9999, -500, 1000});
  assert(p.yaw == 150 && p.pitch == 350 && p.speed == 200);
  p = bounded({-9999, 900, 0});
  assert(p.yaw == -150 && p.pitch == 550 && p.speed == 100);
  assert(inWindow(0, 450) && inWindow(-150, 350) && inWindow(150, 550));
  assert(!inWindow(0, 0) && !inWindow(151, 450) && !inWindow(-151, 450));
  assert(!inWindow(0, 349) && !inWindow(0, 551));
}

void nodTest() {
  Nod nod;
  for (uint32_t start : {uint32_t(100), uint32_t(UINT32_MAX - 100)}) {
    Action action = nod.start(start);
    assert(action.step == Step::Move && action.pose.pitch == 500);
    assert(action.pose.yaw == 0 && action.pose.speed == 150);
    assert(nod.start(start + 1).step == Step::None);
    assert(nod.tick(start + 499, false).step == Step::None);
    assert(nod.tick(start + 500, true).step == Step::None);
    action = nod.tick(start + 501, false);
    assert(action.step == Step::Move && action.pose.pitch == 450);
    assert(action.pose.yaw == 0 && action.pose.speed == 150);
    assert(nod.tick(start + 1000, false).step == Step::None);
    assert(nod.tick(start + 1001, false).step == Step::Finish && !nod.active());
    assert(nod.tick(start + 1600, false).step == Step::None);
  }
  for (int stage : {1, 2}) {
    nod.start(0);
    if (stage == 2) assert(nod.tick(500, false).step == Step::Move);
    const uint32_t since = stage == 1 ? 0 : 500;
    assert(nod.tick(since + 2499, true).step == Step::None);
    assert(nod.tick(since + 2500, false).step == Step::Timeout && !nod.active());
    nod.start(0);
    if (stage == 2) assert(nod.tick(500, false).step == Step::Move);
    nod.cancel();
    assert(!nod.active() && nod.tick(1000, false).step == Step::None);
  }
}

void helloTest() {
  const uint32_t tag = 0x12345678;
  uint8_t bytes[helloSize];
  encodeHello(bytes, tag, 1);
  const uint8_t expected[] = {'S', 'C', 1, 1, 0x78, 0x56, 0x34, 0x12};
  assert(helloSize == 8 && std::memcmp(bytes, expected, helloSize) == 0);
  assert(validHello(bytes, 8, tag, 2));
  assert(!validHello(bytes, 8, tag, 1));
  assert(!validHello(bytes, 8, tag + 1, 2));
  assert(!validHello(nullptr, 8, tag, 2));
  for (int length : {-1, 0, 7, 9}) assert(!validHello(bytes, length, tag, 2));
  for (int i = 0; i < helloSize; ++i) {
    bytes[i] ^= 0x80;
    assert(!validHello(bytes, 8, tag, 2));
    bytes[i] ^= 0x80;
  }
  encodeHello(bytes, tag, 2);
  assert(validHello(bytes, 8, tag, 1));
  assert(!validHello(bytes, 8, tag, 2));
  for (uint32_t start : {uint32_t(0), uint32_t(UINT32_MAX - 100)}) {
    Cooldown cooldown;
    assert(cooldown.allow(start));
    assert(!cooldown.allow(start + 1499));
    assert(cooldown.allow(start + 1500));
  }
}

int main() {
  moodTest();
  poseTest();
  nodTest();
  helloTest();
  std::cout << "PASS: moods, animation, bounds, nod timing/cancel, greeting validation, cooldown, rollover\n";
}

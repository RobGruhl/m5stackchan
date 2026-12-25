#pragma once
#include <stdint.h>

namespace duet {

// These functions also run in the desktop tests. There are no driver calls here.
inline uint32_t elapsed(uint32_t now, uint32_t then) {
  return now - then;  // Unsigned subtraction handles the millis() rollover.
}

enum class Mood { Calm, Happy, Curious, Sleepy, Hello };
struct RGB { uint8_t r, g, b; };
struct Face { Mood mood; bool blink; int gaze; int bob; RGB light; };

inline const char* label(Mood mood) {
  switch (mood) {
    case Mood::Happy: return "Happy";
    case Mood::Curious: return "Curious";
    case Mood::Sleepy: return "Sleepy";
    case Mood::Hello: return "Hello, friend!";
    default: return "Calm";
  }
}

// First experiment: choose a different mix of red, green and blue for Happy.
// Keep each component in the 0..45 range checked by the desktop tests.
inline RGB palette(Mood mood) {
  switch (mood) {
    case Mood::Happy: return {45, 19, 5};
    case Mood::Curious: return {27, 8, 45};
    case Mood::Sleepy: return {4, 8, 20};
    case Mood::Hello: return {8, 45, 19};
    default: return {8, 24, 34};
  }
}

struct Brain {
  Mood mood = Mood::Calm;
  uint32_t changed = 0;

  void react(Mood next, uint32_t now) {
    mood = next;
    changed = now;
  }

  void tick(uint32_t now) {
    const uint32_t duration = mood == Mood::Sleepy ? 10000u : 3500u;
    if (mood != Mood::Calm && elapsed(now, changed) >= duration) react(Mood::Calm, now);
  }

  Face face(uint32_t now) const {
    const uint32_t age = elapsed(now, changed);
    const int phase = int(age % 1600);
    const int wave = phase < 800 ? phase : 1600 - phase;
    const int brightness = 45 + wave * 55 / 800;
    const RGB c = palette(mood);
    const RGB light = {uint8_t(c.r * brightness / 100), uint8_t(c.g * brightness / 100),
                       uint8_t(c.b * brightness / 100)};
    const bool blink = age % 4000 >= 3750;
    const int gaze = mood == Mood::Curious ? (phase < 800 ? -7 : 7) : 0;
    return {mood, blink, gaze, wave / 200 - 2, light};
  }
};

// Angles are tenths of a degree. Speed is the BSP's dimensionless parameter.
// The window limits requested targets. The driver cannot certify physical position.
struct Pose { int yaw, pitch, speed; };
constexpr int yawLimit = 150;
constexpr int pitchMin = 350;
constexpr int pitchMax = 550;

inline int clamp(int value, int lo, int hi) {
  return value < lo ? lo : (value > hi ? hi : value);
}

inline Pose bounded(Pose p) {
  return {clamp(p.yaw, -yawLimit, yawLimit), clamp(p.pitch, pitchMin, pitchMax),
          clamp(p.speed, 100, 200)};
}

inline bool inWindow(int yaw, int pitch) {
  return yaw >= -yawLimit && yaw <= yawLimit && pitch >= pitchMin && pitch <= pitchMax;
}

enum class Step { None, Move, Finish, Timeout };
struct Action { Step step; Pose pose; };

// One finite nod. No queue, repeat or automatic start.
struct Nod {
  int stage = 0;
  uint32_t since = 0;

  bool active() const { return stage != 0; }
  void cancel() { stage = 0; }

  Action start(uint32_t now) {
    if (active()) return {Step::None, {}};
    stage = 1;
    since = now;
    return {Step::Move, bounded({0, 500, 150})};
  }

  Action tick(uint32_t now, bool moving) {
    if (!active()) return {Step::None, {}};
    if (elapsed(now, since) >= 2500) {
      cancel();
      return {Step::Timeout, {}};
    }
    if (moving || elapsed(now, since) < 500) return {Step::None, {}};
    if (stage == 1) {
      stage = 2;
      since = now;
      return {Step::Move, bounded({0, 450, 150})};
    }
    cancel();
    return {Step::Finish, {}};
  }
};

// Eight bytes: 'S', 'C', version, sender ID and little-endian pairing tag.
// The tag filters greetings from other pairs. It is not a secret.
constexpr int helloSize = 8;

inline void encodeHello(uint8_t* out, uint32_t tag, uint8_t id) {
  out[0] = 'S';
  out[1] = 'C';
  out[2] = 1;
  out[3] = id;
  for (int i = 0; i < 4; ++i) out[4 + i] = uint8_t(tag >> (8 * i));
}

inline bool validHello(const uint8_t* in, int n, uint32_t tag, uint8_t own) {
  if (!in || n != helloSize || in[0] != 'S' || in[1] != 'C' || in[2] != 1) return false;
  if (in[3] == own || (in[3] != 1 && in[3] != 2)) return false;
  for (int i = 0; i < 4; ++i) {
    if (in[4 + i] != uint8_t(tag >> (8 * i))) return false;
  }
  return true;
}

struct Cooldown {
  bool used = false;
  uint32_t last = 0;

  bool allow(uint32_t now) {
    if (used && elapsed(now, last) < 1500) return false;
    used = true;
    last = now;
    return true;
  }
};

}  // namespace duet

#pragma once
// USB messages between the robot and tools/claude_brain.py. No driver calls here.
#include <stddef.h>
#include <stdint.h>

namespace duet {

constexpr unsigned voiceRate = 16000;             // 16-bit mono samples
constexpr size_t maxVoiceBytes = voiceRate * 2 * 12;  // 12 seconds
constexpr size_t voiceBlock = 1024;               // The laptop waits for an answer after each block.

inline uint32_t crc32(const uint8_t* data, size_t size) {
  uint32_t crc = 0xFFFFFFFFu;
  while (size--) {
    crc ^= *data++;
    for (int i = 0; i < 8; ++i) crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
  }
  return ~crc;
}

// Encode up to 57 bytes as one 76 character line.
inline void base64Line(const uint8_t* in, size_t size, char* out) {
  static const char* digits = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
  for (size_t i = 0; i < size; i += 3) {
    const uint32_t v = uint32_t(in[i]) << 16 | uint32_t(i + 1 < size ? in[i + 1] : 0) << 8 |
                       uint32_t(i + 2 < size ? in[i + 2] : 0);
    *out++ = digits[v >> 18];
    *out++ = digits[v >> 12 & 63];
    *out++ = i + 1 < size ? digits[v >> 6 & 63] : '=';
    *out++ = i + 2 < size ? digits[v & 63] : '=';
  }
  *out = '\0';
}

// The laptop asks for a picture or recording in pieces, and asks again for any that go missing.
constexpr size_t pieceLine = 57;
constexpr size_t pieceSize = 32 * pieceLine;

// Record in 0.1 second steps while the talk button is held, for 10 seconds at most.
constexpr size_t hearStep = voiceRate / 10;
constexpr size_t maxHearSteps = 100;
constexpr size_t minHearSteps = 4;
static_assert(maxHearSteps * hearStep * 2 <= maxVoiceBytes, "The recording must fit the voice memory");

enum class VoiceEvent { None, Block, Done, Bad };

// Collect exactly one announced clip. Anything unexpected is dropped, never played.
struct VoiceIn {
  uint8_t* data = nullptr;
  size_t expected = 0, got = 0;
  uint32_t crc = 0, lastAt = 0;

  bool active() const { return expected != 0; }
  void cancel() { expected = got = 0; }

  bool begin(size_t size, uint32_t checksum, uint32_t now) {
    cancel();
    if (!data || size == 0 || size % 2 || size > maxVoiceBytes) return false;
    expected = size;
    crc = checksum;
    lastAt = now;
    return true;
  }

  VoiceEvent read(uint8_t byte, uint32_t now) {
    if (!active()) return VoiceEvent::None;
    data[got++] = byte;
    lastAt = now;
    if (got == expected) {
      const bool ok = crc32(data, got) == crc;
      expected = 0;  // Keep got as the length of the finished clip.
      return ok ? VoiceEvent::Done : VoiceEvent::Bad;
    }
    return got % voiceBlock ? VoiceEvent::None : VoiceEvent::Block;
  }

  bool expired(uint32_t now) const { return active() && uint32_t(now - lastAt) >= 2000; }
};

// A tap takes one picture, or a held button records one question.
// Then the robot waits for the laptop's words.
enum class LookStep { Idle, Aiming, Listening, Thinking };

}  // namespace duet

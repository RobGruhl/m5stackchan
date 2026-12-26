#include "../StackChanDuet/Link.h"

#include <cassert>
#include <cstring>
#include <iostream>
#include <vector>

using namespace duet;

int main() {
  const uint8_t digits[] = "123456789";
  assert(crc32(digits, 9) == 0xCBF43926u);
  char line[80];
  base64Line(reinterpret_cast<const uint8_t*>("Man"), 3, line);
  assert(!std::strcmp(line, "TWFu"));
  base64Line(reinterpret_cast<const uint8_t*>("Ma"), 2, line);
  assert(!std::strcmp(line, "TWE="));
  base64Line(reinterpret_cast<const uint8_t*>("M"), 1, line);
  assert(!std::strcmp(line, "TQ=="));
  uint8_t full[57] = {};
  base64Line(full, sizeof(full), line);
  assert(std::strlen(line) == 76);

  VoiceIn in;
  assert(!in.begin(2, 0, 0));  // No memory
  std::vector<uint8_t> memory(maxVoiceBytes);
  in.data = memory.data();
  assert(!in.begin(0, 0, 0) && !in.begin(3, 0, 0) && !in.begin(maxVoiceBytes + 2, 0, 0));
  assert(in.read(1, 0) == VoiceEvent::None);

  std::vector<uint8_t> clip(voiceBlock + 2);
  for (size_t i = 0; i < clip.size(); ++i) clip[i] = uint8_t(i * 7);
  for (bool damaged : {false, true}) {
    assert(in.begin(clip.size(), crc32(clip.data(), clip.size()) ^ (damaged ? 1 : 0), 10));
    int blocks = 0;
    VoiceEvent last = VoiceEvent::None;
    for (uint8_t b : clip) {
      last = in.read(b, 10);
      blocks += last == VoiceEvent::Block;
    }
    assert(blocks == 1 && last == (damaged ? VoiceEvent::Bad : VoiceEvent::Done));
    assert(!in.active() && in.got == clip.size());
  }
  assert(in.begin(2, 0, 0xFFFFFF00u));
  assert(!in.expired(0xFFFFFF00u + 1999) && in.expired(0xFFFFFF00u + 2000));
  in.cancel();
  assert(!in.active() && !in.expired(5000));
  std::cout << "PASS: checksum, picture encoding, voice clip limits, damage and timeouts\n";
}

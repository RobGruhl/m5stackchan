// Compile the actual setup() and loop() against desktop stand-ins.
#include "StackChanDuet.ino"

void advance(uint32_t delta, const char* input = "") {
  clockMs += delta;
  Serial.input = input;
  loop();
  assert(Serial.input.empty());
}

void tapScreen(int x, int y) {
  auto& panel = M5StackChan.panel;
  panel.x = int16_t(x);
  panel.y = int16_t(y);
  panel.down = true;
  advance(50);
  panel.down = false;
  advance(50);
}

void mirrorTest() {
  auto& panel = M5StackChan.panel;
  assert(!camera.on && camera.starts == 0);  // Off until a local tap.
  advance(50, "hello\nhappy\n");
  assert(camera.starts == 0);

  camera.works = false;
  tapScreen(300, 10);
  assert(camera.starts == 1 && !mirror::running && !camera.on);
  camera.works = true;

  tapScreen(300, 10);
  assert(mirror::running && camera.on);
  camera.frameReady = true;
  advance(50);
  assert(panel.labels == "PICTURESTOPCAMERA OFF" && camera.held == 0);
  const Mood before = brain.mood;
  tapScreen(200, 150);
  tapScreen(20, 150);
  assert(brain.mood == before && mirror::running);
  tapScreen(300, 10);
  assert(!mirror::running && !camera.on);
  assert(panel.labels.find("MIRROR") != std::string::npos);

  // A camera that stops sending frames turns itself off.
  tapScreen(300, 10);
  camera.frameReady = false;
  advance(2000);
  assert(camera.on);
  advance(1100);
  assert(!camera.on && !mirror::running);

  tapScreen(300, 10);
  camera.frameReady = true;
  assert(camera.on);
  panel.y = 220;
  panel.down = true;
  advance(50);
  panel.down = false;
  assert(locked && !camera.on && !mirror::running);
  const int starts = camera.starts;
  tapScreen(300, 10);
  assert(camera.starts == starts);
}

void tapHead() {
  auto& sensor = M5StackChan.TouchSensor;
  sensor.release = sensor.clicked = true;
  advance(50);
  sensor.release = sensor.clicked = false;
}

bool said(const char* text) { return Serial.output.find(text) != std::string::npos; }

void takePicture() {
  advance(50, "brain\n");
  Serial.output.clear();
  tapHead();
  assert(look == LookStep::Aiming && camera.on);
  for (int i = 0; i < 20 && look == LookStep::Aiming; ++i) advance(50);
  assert(look == LookStep::Thinking && !camera.on && camera.held == 0);
}

void sendWords(const std::string& clip, uint32_t crc) {
  char line[32];
  std::snprintf(line, sizeof(line), "say %u %08x\n", unsigned(clip.size()), unsigned(crc));
  Serial.output.clear();
  advance(5, line);
  if (!said("@READY")) return;
  Serial.input = clip;
  while (!Serial.input.empty()) loop();
}

void lookTest() {
  auto& speaker = M5.Speaker;
  camera.frameReady = true;
  // Without the laptop, a tap still plays the greeting and never opens the camera.
  tapHead();
  assert(speaker.plays == 1 && camera.starts == 0);
  speaker.playing = false;
  advance(50, "brain\n");
  advance(6000);
  tapHead();
  assert(speaker.plays == 2 && camera.starts == 0);
  speaker.playing = false;

  // The laptop alone cannot take a picture or make the robot talk.
  std::string clip(3000, 'x');
  const uint32_t crc = crc32(reinterpret_cast<const uint8_t*>(clip.data()), clip.size());
  advance(50, "brain\n");
  sendWords(clip, crc);
  assert(said("@NO") && speaker.answers == 0 && camera.starts == 0);

  takePicture();
  assert(said("@LOOK 1000 ") && !said("="));
  Serial.output.clear();
  advance(5, "get 0\n");
  assert(said("=0 AAAA") && said("\n=969 ") && said("#"));
  Serial.output.clear();
  advance(5, "get 912\n");  // Any piece can be asked for again.
  assert(said("=912 ") && said("=969 ") && !said("=1026 "));
  Serial.output.clear();
  advance(5, "get 1000\n");
  assert(said("@NO"));
  assert(M5StackChan.panel.labels.find("Thinking") != std::string::npos);
  tapHead();  // Ignored while thinking.
  assert(camera.starts == 1 && look == LookStep::Thinking);
  sendWords(clip, crc);
  assert(said("@MORE") && said("@PLAY") && speaker.answers == 1 && speaker.samples == 1500);
  assert(look == LookStep::Idle && brain.mood == Mood::Happy);
  speaker.playing = false;

  Serial.output.clear();
  advance(5, "get 0\n");  // The picture is gone once it is answered.
  assert(said("@NO") && !picture);

  // The laptop can give up at once.
  takePicture();
  advance(5, "skip\n");
  assert(look == LookStep::Idle && !picture && brain.mood == Mood::Calm);

  // Damaged, unfinished and missing answers all end quietly.
  takePicture();
  sendWords(clip, crc ^ 1);
  assert(said("@BAD") && look == LookStep::Idle);
  takePicture();
  advance(5, "say 3000 00000000\n");
  advance(2000);
  assert(said("@BAD") && !voiceIn.active() && look == LookStep::Idle);
  takePicture();
  advance(60000);
  assert(look == LookStep::Idle && speaker.answers == 1);

  // STOP cancels the wait, and late words stay silent.
  takePicture();
  auto& panel = M5StackChan.panel;
  panel.y = 220;
  panel.down = true;
  advance(50);
  panel.down = false;
  assert(!picture);
  sendWords(clip, crc);
  assert(locked && said("@NO") && speaker.answers == 1 && !camera.on);
}

void holdTalk(int steps) {
  auto& panel = M5StackChan.panel;
  advance(50, "brain\n");
  Serial.output.clear();
  panel.x = 240;
  panel.y = 150;
  panel.down = true;
  advance(5);
  for (int i = 0; i < steps; ++i) {
    M5.Mic.queued = 0;  // Both queued steps finish.
    advance(100);
  }
  panel.down = false;
  advance(100);
  if (steps < 50) assert(look == LookStep::Listening);
  advance(100);
  assert(!M5.Mic.open && M5.Speaker.open);
}

void talkTest() {
  auto& panel = M5StackChan.panel;
  tapScreen(240, 150);  // Without the laptop this is still the Hello button.
  assert(brain.mood == Mood::Hello && !M5.Mic.open && look == LookStep::Idle);

  M5.Mic.works = false;
  advance(50, "brain\n");
  tapScreen(240, 150);
  assert(look == LookStep::Idle && M5.Speaker.open && brain.mood == Mood::Hello);
  M5.Mic.works = true;

  holdTalk(0);  // Too short to be a question.
  assert(look == LookStep::Idle && !said("@HEAR") && said("Hold the button"));

  M5.Speaker.playing = true;  // Holding the button interrupts the robot.
  holdTalk(5);
  assert(look == LookStep::Thinking && said("@HEAR 32000 ") && !M5.Speaker.playing);
  Serial.output.clear();
  advance(5, "get 0\n");
  assert(said("=0 BwAHAAcA") && said("=1767 ") && !said("=1824 "));
  std::string clip(3000, 'x');
  sendWords(clip, crc32(reinterpret_cast<const uint8_t*>(clip.data()), clip.size()));
  assert(said("@PLAY") && look == LookStep::Idle && camera.starts == 0);
  M5.Speaker.playing = false;

  holdTalk(120);  // Stops by itself at 10 seconds.
  assert(said("@HEAR 320000 ") && look == LookStep::Thinking);
  advance(5, "skip\n");
  assert(look == LookStep::Idle);

  // Sliding down into STOP ends the recording.
  advance(50, "brain\n");
  panel.y = 150;
  panel.down = true;
  advance(5);
  assert(M5.Mic.open);
  panel.y = 220;
  advance(5);
  panel.down = false;
  assert(locked && !M5.Mic.open && look == LookStep::Idle);
  advance(50, "brain\n");
  tapScreen(240, 150);
  assert(!M5.Mic.open);
}

void motionTest() {
  auto& m = M5StackChan.Motion;
  advance(1, "nod\n");
  assert(!armed && m.moves == 0);
  m.pitch = 0;
  advance(1, "arm\nnod\n");
  assert(!armed && m.moves == 0);
  m.pitch = 450;
  advance(1, "arm\n");
  assert(armed);
  advance(10000, "nod\n");
  assert(!armed && m.moves == 0);

  // A rejected recheck consumes an earlier permission, even if the reported
  // position is back in range on the next pass.
  for (const char* refused : {"arm\n", "nod\n"}) {
    advance(1, "arm\n");
    assert(armed);
    m.pitch = 100;
    advance(1, refused);
    assert(!armed && m.moves == 0);
    m.pitch = 450;
    advance(1, "nod\n");
    assert(!armed && m.moves == 0);
  }

  advance(1, "arm\n");
  advance(1, "nod\n");
  assert(armed && m.moves == 1 && m.pitch == 500);
  advance(499, "arm\nnod\n");
  assert(m.moves == 1);
  advance(1);
  assert(m.moves == 2 && m.pitch == 450);
  advance(500);
  assert(m.moves == 2 && !armed && !nod.active());
  advance(50, "arm\nnod\n");
  m.moving = true;
  advance(2500);
  assert(locked && !nod.active() && !armed && !m.moving);
}

int main(int argc, char** argv) {
  assert(argc == 2);
  const std::string test = argv[1];
  auto& m = M5StackChan.Motion;
  auto& panel = M5StackChan.panel;
  auto& sensor = M5StackChan.TouchSensor;
  if (test == "portrait") {
    panel.w = 240;
    panel.h = 320;
  }
  if (test == "allocation") panel.memoryAvailable = false;
  setup();
  assert(panel.rotation == 0 && m.moves == 0 && !m.torque && !armed && !radioReady);
  if (test == "portrait" || test == "allocation") {
    assert(!canvasOK && locked && !M5StackChan.powered);
    advance(100, "arm\nnod\nhello\nstatus\n");
    assert(!armed && locked && m.moves == 0);
    assert(Serial.output.find("display=FAILED") != std::string::npos);
    return 0;
  }

  assert(canvasOK && !locked);
  advance(50, "status\r\n");
  assert(Serial.output.find("display=320x240 armed=0 locked=0") != std::string::npos);
  assert(Serial.output.find("front/middle/back=1/2/0") != std::string::npos);
  if (test == "touch") {
    sensor.forward = true;
    advance(50);
    assert(brain.mood == Mood::Curious);
    sensor.forward = false;
    sensor.release = sensor.clicked = true;
    advance(50);
    assert(brain.mood == Mood::Curious);
    assert(M5.Speaker.plays == 0);
    // A plain tap speaks once. Another tap cannot overlap the clip.
    advance(50);
    assert(brain.mood == Mood::Happy && M5.Speaker.plays == 1);
    advance(50);
    assert(M5.Speaker.plays == 1);
    sensor.release = sensor.clicked = false;
    panel.down = true;
    panel.x = 170;
    panel.y = 204;
    advance(50);
    assert(brain.mood == Mood::Hello);
    panel.y = 205;
    advance(50, "arm\nnod\nhello\nstatus\n");
    assert(locked && m.moves == 0 && !M5.Speaker.playing);
    sensor.release = sensor.clicked = true;
    advance(50);
    sensor.release = sensor.clicked = false;
    assert(M5.Speaker.plays == 1);
  } else if (test == "mirror") {
    mirrorTest();
  } else if (test == "look") {
    lookTest();
  } else if (test == "talk") {
    talkTest();
  } else if (test == "motion") {
    assert(DUET_ENABLE_MOTION);
    motionTest();
  } else {
    assert(test == "serial" && !DUET_ENABLE_MOTION);
    advance(50, "arm\nnod\nhappy\n");
    assert(!armed && m.moves == 0 && !M5StackChan.powered && brain.mood == Mood::Happy);
    advance(50, "stop\n");
  }

  assert(locked && !armed && !M5StackChan.powered);
  assert(M5StackChan.r == 25 && M5StackChan.g == 0 && M5StackChan.b == 0);
  const int priorMoves = m.moves;
  advance(20000, "hello\narm\nnod\nhappy\nstatus\n");
  assert(m.moves == priorMoves && locked && !armed);
  assert(panel.labels.find("STOPPED") != std::string::npos);
  assert(Serial.output.find("locked=1") != std::string::npos);
}

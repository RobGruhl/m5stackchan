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

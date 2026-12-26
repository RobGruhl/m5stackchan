#include <M5StackChan.h>
#include <cstring>
#include <initializer_list>
#include "Config.h"
#include "Behavior.h"
#include "Inputs.h"
#include "Mirror.h"
#include "Radio.h"
#include "Voice.h"
#include "Link.h"

using namespace duet;

Brain brain;
ScreenInput screen;
TopInput top;
CommandLine command;
Nod nod;
bool armed = false;
bool locked = false;
bool canvasOK = false;
bool radioReady = false;
uint32_t armedAt = 0;
uint32_t lastFrame = 0;
VoiceIn voiceIn;
LookStep look = LookStep::Idle;
bool brainSeen = false;
bool mirrorWasOn = false;
uint32_t brainAt = 0;
uint32_t lookAt = 0;
uint32_t aimFrom = 0;
uint32_t heldAt = 0;
size_t hearSteps = 0;

const char* motionLabel() {
  if (locked) return "STOPPED";
  if (nod.active()) return "MOVING";
  if (armed) return "ARMED";
  return DUET_ENABLE_MOTION ? "DISARMED" : "MOTION OFF";
}

const char* radioLabel() {
  if (!DUET_ENABLE_RADIO) return "OFF";
  return radioReady ? "READY" : "UNAVAILABLE";
}

M5Canvas& faceBuffer() {
  // Bind the sprite to the initialized display, after M5StackChan.begin().
  static M5Canvas buffer(&M5StackChan.Display());
  return buffer;
}

bool brainReady(uint32_t now);

void drawControls(M5Canvas& canvas) {
  // Shared by the face and the mirror, so STOP and the camera button never move.
  const auto red = canvas.color565(156, 35, 48);
  const auto dark = canvas.color565(30, 48, 66);
  canvas.fillRect(0, stopTop, screenWidth, screenHeight - stopTop, red);
  canvas.setTextSize(2);
  canvas.setTextColor(TFT_WHITE, red);
  canvas.drawCenterString("STOP", screenWidth / 2, stopTop + 10);
  const auto button = mirror::running ? red : dark;
  canvas.fillRoundRect(mirrorLeft + 2, 2, screenWidth - mirrorLeft - 4, mirrorBottom - 10, 6, button);
  canvas.setTextSize(1);
  canvas.setTextColor(TFT_WHITE, button);
  canvas.drawCenterString(mirror::running ? "CAMERA OFF" : "MIRROR", (mirrorLeft + screenWidth) / 2, 13);
}

void drawFace(uint32_t now) {
  M5Canvas& canvas = faceBuffer();
  const auto bg = canvas.color565(11, 20, 31);
  const auto ink = canvas.color565(175, 238, 225);
  const auto warm = canvas.color565(250, 151, 119);
  const auto red = canvas.color565(156, 35, 48);

  canvas.fillScreen(bg);
  if (locked) {
    canvas.fillRect(0, 78, screenWidth, 54, red);
    canvas.setTextColor(TFT_WHITE, red);
    canvas.setTextSize(3);
    canvas.drawCenterString("STOPPED", screenWidth / 2, 93);
    canvas.setTextColor(ink, bg);
    canvas.setTextSize(2);
    canvas.drawCenterString("Reset to resume", screenWidth / 2, 153);
    canvas.pushSprite(0, 0);
    return;
  }

  const Face f = brain.face(now);
  canvas.setTextSize(1);
  canvas.setTextColor(ink, bg);
  canvas.setCursor(10, 9);
  canvas.printf("DUET %u    %s    RADIO %s", ROBOT_ID, motionLabel(), radioLabel());

  // Eyes, mouth and cheeks. Change the Happy branch for a first experiment.
  const int y = 83 + f.bob;
  for (int x : {101, 219}) {
    x += f.gaze;
    if (f.blink || f.mood == Mood::Sleepy) {
      canvas.fillRoundRect(x - 23, y - 3, 46, 6, 3, ink);
    } else if (f.mood == Mood::Happy || f.mood == Mood::Hello) {
      canvas.fillCircle(x, y, 23, ink);
      canvas.fillCircle(x, y + 11, 23, bg);
    } else {
      canvas.fillRoundRect(x - 17, y - 25, 34, 50, 14, ink);
      canvas.fillCircle(x + 5, y - 10, 4, bg);
    }
  }
  if (f.mood == Mood::Curious) {
    canvas.drawCircle(160, 129, 10, ink);
  } else if (f.mood == Mood::Sleepy) {
    canvas.fillRoundRect(147, 125, 26, 5, 2, ink);
  } else {
    canvas.fillCircle(160, 123, 20, ink);
    canvas.fillRect(138, 101, 44, 22, bg);
  }
  if (f.mood == Mood::Happy || f.mood == Mood::Hello) {
    canvas.fillCircle(68, 119, 7, warm);
    canvas.fillCircle(252, 119, 7, warm);
  }

  canvas.setTextSize(2);
  canvas.drawCenterString(look == LookStep::Thinking ? "Thinking..." : look == LookStep::Listening ? "Listening..." : label(f.mood), screenWidth / 2, 154);
  canvas.setTextSize(1);
  canvas.drawCenterString(f.mood == Mood::Sleepy ? "WAKE" : "SLEEP", 80, 187);
  canvas.drawCenterString(brainReady(now) ? "HOLD TO TALK" : "HELLO", 240, 187);
  drawControls(canvas);
  canvas.pushSprite(0, 0);
  M5StackChan.showRgbColor(f.light.r, f.light.g, f.light.b);
}

// 0 is silent and 255 is full volume. 204 is 80%. Lower it if the speaker rattles.
constexpr uint8_t voiceVolume = 204;

void speakGreeting() {
  // The recorded name belongs to robot 1. Playback continues in the background.
  if (ROBOT_ID != 1 || locked || M5.Speaker.isPlaying()) return;
  M5.Speaker.setVolume(voiceVolume);
  if (!M5.Speaker.playWav(greetingWav, sizeof(greetingWav))) Serial.println("Voice unavailable.");
}

void endLook();

void stopMotion() {
  // Latching software stop. The battery can keep the robot powered after USB removal.
  if (locked) return;
  nod.cancel();
  armed = false;
  locked = true;
  M5.Speaker.stop();
  if (look == LookStep::Listening) M5.Mic.end();
  endLook();
  voiceIn.cancel();
#if DUET_ENABLE_MOTION
  M5StackChan.Motion.stop();
  M5StackChan.Motion.setTorqueEnabled(false);
  M5StackChan.setServoPowerEnabled(false);
#endif
  M5StackChan.showRgbColor(25, 0, 0);
  if (canvasOK) drawFace(millis());
  mirror::stop();
  Serial.println("STOP latched. Reset required. Power off if unsafe.");
}

#if DUET_ENABLE_MOTION
bool withinStartingWindow() {
  return inWindow(M5StackChan.Motion.getCurrentXAngle(),
                  M5StackChan.Motion.getCurrentYAngle());
}

void applyNod(duet::Action action) {
  if (action.step == Step::Timeout) {
    stopMotion();
  } else if (action.step == Step::Move && armed && !locked) {
    const Pose p = bounded(action.pose);
    M5StackChan.Motion.move(p.yaw, p.pitch, p.speed);
  } else if (action.step == Step::Finish) {
    M5StackChan.Motion.setTorqueEnabled(false);
    armed = false;
    Serial.println("Nod done. Disarmed.");
  }
}
#endif

void toggleMirror(uint32_t now) {
  if (mirror::running) {
    mirror::stop();
    Serial.println("Mirror off");
  } else {
    Serial.println(mirror::start(now) ? "Mirror on" : "Camera unavailable.");
  }
}

void drawMirror(uint32_t now) {
  M5Canvas& canvas = faceBuffer();
  if (mirror::draw(canvas, now)) {
    drawControls(canvas);
    canvas.pushSprite(0, 0);
  } else if (mirror::stalled(now)) {
    mirror::stop();
    Serial.println("No picture from the camera. Mirror off.");
  }
}

// The laptop says "brain" every two seconds while tools/claude_brain.py runs.
bool brainReady(uint32_t now) { return brainSeen && elapsed(now, brainAt) < 6000; }

// Only a local head tap starts this. Returns false if the usual greeting should play.
bool beginLook(uint32_t now) {
  if (look != LookStep::Idle) return true;
  if (!brainReady(now)) return false;
  if (M5.Speaker.isPlaying()) return true;
  mirrorWasOn = mirror::running;
  if (!mirror::start(now)) return false;
  aimFrom = mirror::framesShown;
  look = LookStep::Aiming;
  return true;
}

uint8_t* picture = nullptr;
size_t pictureSize = 0;
// What the laptop may ask for: the picture above, or a recording in the voice memory.
const uint8_t* outgoing = nullptr;
size_t outgoingSize = 0;

void offer(const char* kind, const uint8_t* data, size_t size, uint32_t now) {
  outgoing = data;
  outgoingSize = size;
  look = LookStep::Thinking;
  lookAt = now;
  brain.react(Mood::Curious, now);
  Serial.printf("@%s %u %08x\n", kind, unsigned(size), unsigned(crc32(data, size)));
}

void endLook() {
  look = LookStep::Idle;
  free(picture);
  picture = nullptr;
  pictureSize = 0;
  outgoing = nullptr;
  outgoingSize = 0;
}

// The speaker and microphone share one sound port, so only one can be open.
bool beginListening(uint32_t now) {
  if (look != LookStep::Idle || !voiceIn.data || !brainReady(now)) return false;
  M5.Speaker.stop();
  M5.Speaker.end();
  if (!M5.Mic.begin()) {
    M5.Speaker.begin();
    Serial.println("Microphone unavailable.");
    return false;
  }
  hearSteps = 0;
  heldAt = now;
  look = LookStep::Listening;
  brain.react(Mood::Curious, now);
  return true;
}

void tickListening(uint32_t now) {
  if (screen.wasDown) heldAt = now;
  const bool letGo = elapsed(now, heldAt) >= 200;
  int16_t* sound = reinterpret_cast<int16_t*>(voiceIn.data);
  while (!letGo && hearSteps < maxHearSteps && M5.Mic.isRecording() < 2 &&
         M5.Mic.record(sound + hearSteps * hearStep, hearStep, voiceRate)) {
    ++hearSteps;
  }
  const size_t waiting = M5.Mic.isRecording();
  if (!letGo && (hearSteps < maxHearSteps || waiting)) return;
  const size_t done = hearSteps > waiting ? hearSteps - waiting : 0;
  M5.Mic.end();
  M5.Speaker.begin();
  if (done < minHearSteps) {
    endLook();
    brain.react(Mood::Calm, now);
    Serial.println("Hold the button while you talk.");
  } else {
    offer("HEAR", voiceIn.data, done * hearStep * 2, now);
  }
}

void sendPiece(const char* line) {
  unsigned start = 0;
  if (look != LookStep::Thinking || !outgoing || sscanf(line, "get %u", &start) != 1 ||
      start >= outgoingSize) {
    Serial.println("@NO");
    return;
  }
  // Some exact byte patterns stalled over USB. Vary the length so a repeat never looks the same.
  static unsigned tries = 0;
  Serial.println("#############" + tries++ % 13);
  for (size_t at = start; at < outgoingSize && at < start + pieceSize; at += pieceLine) {
    char text[96];
    const int used = snprintf(text, sizeof(text), "=%u ", unsigned(at));
    const size_t left = outgoingSize - at;
    base64Line(outgoing + at, left < pieceLine ? left : pieceLine, text + used);
    Serial.println(text);
  }
}

void tickLook(uint32_t now) {
  if (look == LookStep::Aiming) {
    if (!mirror::running) {
      endLook();
    } else if (mirror::framesShown - aimFrom >= 12) {
      // The live view gave the camera time to adjust, and showed what it will send.
      if (!mirror::snapshot(&picture, &pictureSize)) return;
      if (!mirrorWasOn) mirror::stop();
      offer("LOOK", picture, pictureSize, now);
    }
  } else if (look == LookStep::Listening) {
    tickListening(now);
  } else if (look == LookStep::Thinking) {
    if (brain.mood != Mood::Curious) brain.react(Mood::Curious, now);
    if (elapsed(now, lookAt) >= 60000) {
      endLook();
      Serial.println("No answer from the laptop.");
    }
  }
}

void beginVoice(const char* line, uint32_t now) {
  unsigned size = 0, crc = 0;
  // Words are only accepted as the answer to a tap.
  const bool ok = look == LookStep::Thinking && !M5.Speaker.isPlaying() &&
                  sscanf(line, "say %u %x", &size, &crc) == 2 && voiceIn.begin(size, crc, now);
  if (ok) outgoing = nullptr;  // The words reuse the recording's memory.
  Serial.println(ok ? "@READY" : "@NO");
}

void readVoice(int byte, uint32_t now) {
  switch (voiceIn.read(uint8_t(byte), now)) {
    case VoiceEvent::None: break;
    case VoiceEvent::Block: Serial.println("@MORE"); break;
    case VoiceEvent::Bad:
      endLook();
      Serial.println("@BAD");
      break;
    case VoiceEvent::Done:
      endLook();
      brain.react(Mood::Happy, now);
      M5.Speaker.setVolume(voiceVolume);
      M5.Speaker.playRaw(reinterpret_cast<const int16_t*>(voiceIn.data), voiceIn.got / 2, voiceRate);
      Serial.println("@PLAY");
      break;
  }
}

void localHello(uint32_t now) {
  brain.react(Mood::Hello, now);
  radio::hello(now);
}

void runCommand(const char* line, uint32_t now) {
  if (!strcmp(line, "stop")) {
    stopMotion();
    return;
  }
  if (!strcmp(line, "status")) {
    Serial.printf("DUET %u display=%s armed=%d locked=%d motion_build=%d radio_build=%d radio=%s channel=%d\n",
                  ROBOT_ID, canvasOK ? "320x240" : "FAILED", armed, locked,
                  DUET_ENABLE_MOTION, DUET_ENABLE_RADIO, radioLabel(), RADIO_CHANNEL);
    Serial.printf("mirror=%d\n", mirror::running);
    const auto& zones = M5StackChan.TouchSensor.getIntensities();
    Serial.printf("Top touch front/middle/back=%u/%u/%u\n",
                  unsigned(zones[0]), unsigned(zones[1]), unsigned(zones[2]));
#if DUET_ENABLE_MOTION
    if (!locked) {
      Serial.printf("BSP estimates in tenths of a degree: yaw=%d pitch=%d\n",
                    M5StackChan.Motion.getCurrentXAngle(), M5StackChan.Motion.getCurrentYAngle());
    }
#endif
    return;
  }
  if (!strcmp(line, "brain")) {
    brainSeen = true;
    brainAt = now;
    return;
  }
  if (!strncmp(line, "get ", 4)) {
    sendPiece(line);
    return;
  }
  if (!strcmp(line, "skip")) {
    // The laptop gave up on this tap.
    if (look == LookStep::Thinking) {
      endLook();
      if (!locked) brain.react(Mood::Calm, now);
    }
    return;
  }
  if (!strncmp(line, "say ", 4)) {
    beginVoice(line, now);
    return;
  }
  if (locked) return;

  if (!strcmp(line, "happy")) {
    brain.react(Mood::Happy, now);
  } else if (!strcmp(line, "sleep")) {
    brain.react(Mood::Sleepy, now);
  } else if (!strcmp(line, "hello")) {
    localHello(now);
#if DUET_ENABLE_MOTION
  } else if (nod.active() && (!strcmp(line, "arm") || !strcmp(line, "nod"))) {
    Serial.println("Nod already in progress. No request queued.");
  } else if (!strcmp(line, "arm")) {
    // A failed recheck must revoke any earlier permission to move.
    armed = withinStartingWindow();
    if (armed) {
      armedAt = now;
      Serial.println("Armed for 10 seconds. Type nod only with clear space.");
    } else {
      Serial.println("Not armed. Outside starting window. Do not force head.");
    }
  } else if (!strcmp(line, "nod")) {
    if (armed && elapsed(now, armedAt) < 10000 && withinStartingWindow()) {
      applyNod(nod.start(now));
    } else {
      armed = false;
      Serial.println("Nod refused. Disarmed. Check status and arm locally.");
    }
#endif
  } else {
    Serial.println("Commands: status happy sleep hello stop");
#if DUET_ENABLE_MOTION
    Serial.println("Motion build: arm nod");
#endif
  }
}

void setup() {
  Serial.setRxBufferSize(2 * voiceBlock);
  Serial.begin(115200);
  M5StackChan.begin();  // The BSP powers the servo rail during initialization.
  M5StackChan.Motion.setTorqueEnabled(false);
#if !DUET_ENABLE_MOTION
  M5StackChan.setServoPowerEnabled(false);
#endif

  auto& display = M5StackChan.Display();
  // The CoreS3 ILI9342 panel is already landscape at rotation 0.
  display.setRotation(0);
  if (fitsScreen(display.width(), display.height())) {
    M5Canvas& buffer = faceBuffer();
    buffer.setColorDepth(16);
    canvasOK = buffer.createSprite(screenWidth, screenHeight) != nullptr;
  }
  if (!canvasOK) {
    stopMotion();
    display.fillScreen(TFT_BLACK);
    display.setCursor(0, 0);
    display.print("Display error. STOPPED. See serial.");
    Serial.printf("Display %dx%d. Need 320x240 and a 16-bit sprite. Check board and PSRAM.\n",
                  (int)display.width(), (int)display.height());
    return;
  }

  voiceIn.data = static_cast<uint8_t*>(ps_malloc(maxVoiceBytes));
  radioReady = radio::begin();
  Serial.printf("DUET %u radio %s. Type status.\n", ROBOT_ID, radioLabel());
  brain.react(Mood::Calm, millis());
}

void handleTouch(uint32_t now) {
  int16_t x = 0, y = 0;
  const bool down = M5StackChan.Display().getTouch(&x, &y);
  switch (screen.read(down, x, y)) {
    case ScreenEvent::Stop: stopMotion(); return;
    case ScreenEvent::Mirror: toggleMirror(millis()); break;
    case ScreenEvent::ToggleSleep:
      if (mirror::running) break;  // The face buttons are hidden by the picture.
      brain.react(brain.mood == Mood::Sleepy ? Mood::Calm : Mood::Sleepy, now);
      break;
    case ScreenEvent::Hello:
      if (!mirror::running && look == LookStep::Idle && !beginListening(now)) localHello(now);
      break;
    case ScreenEvent::None: break;
  }

  auto& ts = M5StackChan.TouchSensor;
  switch (top.read(ts.wasSwipedForward(), ts.wasSwipedBackward(), ts.wasClicked(), ts.wasReleased())) {
    case TopEvent::Forward:
      brain.react(Mood::Curious, now);
      Serial.println("Top front to back -> Curious");
      break;
    case TopEvent::Backward:
      brain.react(Mood::Sleepy, now);
      Serial.println("Top back to front -> Sleepy");
      break;
    case TopEvent::Tap:
      brain.react(Mood::Happy, now);
      if (!beginLook(now)) speakGreeting();
      Serial.println("Top tap -> Happy");
      break;
    case TopEvent::None: break;
  }
}

void loop() {
  M5StackChan.update();
  const uint32_t now = millis();
#if DUET_ENABLE_MOTION
  if (armed && !nod.active() && elapsed(now, armedAt) >= 10000) armed = false;
#endif
  if (!locked) handleTouch(now);

  // Always drain the queue. A received greeting has no reply or movement path.
  if (radio::poll(now) && !locked) {
    brain.react(Mood::Hello, now);
    Serial.println("HELLO received");
  }
  if (voiceIn.expired(now)) {
    voiceIn.cancel();
    endLook();
    Serial.println("@BAD");
  }
  for (size_t i = 0; i < (voiceIn.active() ? voiceBlock : 64) && Serial.available(); ++i) {
    if (voiceIn.active()) {
      readVoice(Serial.read(), now);
      continue;
    }
    const char* line = command.read(Serial.read());
    if (line) runCommand(line, now);
  }

#if DUET_ENABLE_MOTION
  if (nod.active() && !locked) applyNod(nod.tick(now, M5StackChan.Motion.isMoving()));
#endif
  if (!locked && canvasOK) {
    brain.tick(now);
    tickLook(now);
    if (elapsed(now, lastFrame) >= 50) {
      lastFrame = now;
      if (mirror::running) drawMirror(millis());
      else drawFace(now);
    }
  }
  delay(5);
}

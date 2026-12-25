#include <M5StackChan.h>
#include <cstring>
#include <initializer_list>
#include "Config.h"
#include "Behavior.h"
#include "Radio.h"
using namespace duet;
Brain brain;
Nod nod;
bool armed=false, locked=false, screenDown=false;
uint32_t armedAt=0,lastFrame=0;
M5Canvas canvas(&M5StackChan.Display());
bool canvasOK=false;
char command[24]; unsigned cmdLen=0; bool overflowed=false;

void drawFace(uint32_t now){
  Face f=brain.face(now);
  auto bg=canvas.color565(11,20,31), ink=canvas.color565(175,238,225);
  auto warm=canvas.color565(250,151,119);
  canvas.fillScreen(bg);
  canvas.setTextSize(1);canvas.setTextColor(ink,bg);
  canvas.setCursor(10,10);canvas.printf("DUET %u   %s",ROBOT_ID,locked?"STOPPED":armed?"ARMED":"NO MOTION");
  int y=97+f.bob;
  for(int x: {101,219}){
    x+=f.gaze;
    if(f.blink||f.mood==Mood::Sleepy)canvas.fillRoundRect(x-23,y-3,46,6,3,ink);
    else if(f.mood==Mood::Happy||f.mood==Mood::Hello){
      canvas.fillCircle(x,y,23,ink);canvas.fillCircle(x,y+11,23,bg);
    }else{canvas.fillRoundRect(x-17,y-25,34,50,14,ink);canvas.fillCircle(x+5,y-10,4,bg);}
  }
  if(f.mood==Mood::Curious)canvas.drawCircle(160,151,10,ink);
  else if(f.mood==Mood::Sleepy)canvas.fillRoundRect(147,147,26,5,2,ink);
  else{canvas.fillCircle(160,145,20,ink);canvas.fillRect(138,123,44,22,bg);}
  if(f.mood==Mood::Happy||f.mood==Mood::Hello){canvas.fillCircle(68,133,7,warm);canvas.fillCircle(252,133,7,warm);}
  canvas.setCursor(10,180);canvas.setTextSize(2);canvas.print(label(f.mood));
  canvas.setTextSize(1);canvas.setCursor(10,220);canvas.print("LEFT: sleep RIGHT: hello BOTTOM: stop");
  canvas.pushSprite(0,0);
  // Dim breathing lights, or constant red when stopped.
  if(locked)M5StackChan.showRgbColor(25,0,0);
  else M5StackChan.showRgbColor(f.light.r,f.light.g,f.light.b);
}
void stopMotion(){
  // Latching stop; requires reset. Not a certified emergency stop.
  nod.cancel();armed=false;locked=true;
#if DUET_ENABLE_MOTION
  M5StackChan.Motion.stop();
  M5StackChan.Motion.setTorqueEnabled(false);
  M5StackChan.setServoPowerEnabled(false);
#endif
  Serial.println("STOP latched; reset required. Power off if unsafe.");
}
void apply(Action a){
#if DUET_ENABLE_MOTION
  if(a.step==Step::Timeout){stopMotion();return;}
  if(a.step==Step::Move&&armed&&!locked){Pose p=bounded(a.pose);M5StackChan.Motion.move(p.yaw,p.pitch,p.speed);}
  if(a.step==Step::Finish){M5StackChan.Motion.setTorqueEnabled(false);armed=false;Serial.println("Nod done; disarmed");}
#else
  (void)a;
#endif
}
void runCommand(const char* s,uint32_t now){
  if(!strcmp(s,"stop")){stopMotion();return;}
  if(!strcmp(s,"status")){
    Serial.printf("armed=%d locked=%d motion_build=%d radio_build=%d\n",armed,locked,DUET_ENABLE_MOTION,DUET_ENABLE_RADIO);
#if DUET_ENABLE_MOTION
    if(!locked)Serial.printf("BSP angle estimates x=%d y=%d (tenths of degree)\n",M5StackChan.Motion.getCurrentXAngle(),M5StackChan.Motion.getCurrentYAngle());
#endif
    return;
  }
  if(locked)return;
  if(!strcmp(s,"happy"))brain.react(Mood::Happy,now);
  else if(!strcmp(s,"sleep"))brain.react(Mood::Sleepy,now);
  else if(!strcmp(s,"hello")){brain.react(Mood::Hello,now);radio::hello(now);}
#if DUET_ENABLE_MOTION
  else if(!strcmp(s,"arm")){
    if(!nod.active() && inWindow(M5StackChan.Motion.getCurrentXAngle(),M5StackChan.Motion.getCurrentYAngle())){
      armed=true;armedAt=now;Serial.println("Armed for 10 seconds. Type nod only with clear space.");
    }else Serial.println("Not armed: busy or outside starting window. Do not force head.");
  }else if(!strcmp(s,"nod")){
    if(armed&&!nod.active()&&elapsed(now,armedAt)<10000&&inWindow(M5StackChan.Motion.getCurrentXAngle(),M5StackChan.Motion.getCurrentYAngle()))apply(nod.start(now));
    else Serial.println("Nod refused; check status and arm locally.");
  }
#endif
  else Serial.println("Commands: status happy sleep hello stop; motion build: arm nod");
}
void setup(){
  Serial.begin(115200);
  M5StackChan.begin(); // BSP itself powers servos briefly at init; see README.
  M5StackChan.Motion.setTorqueEnabled(false);
#if !DUET_ENABLE_MOTION
  M5StackChan.setServoPowerEnabled(false);
#endif
  auto& display=M5StackChan.Display();display.setRotation(1);
  canvas.setColorDepth(16);canvasOK=canvas.createSprite(320,240)!=nullptr;
  if(!canvasOK){display.fillScreen(TFT_BLACK);display.setCursor(0,0);display.print("Display buffer failed. Use serial; motion locked.");stopMotion();}
  Serial.printf("Duet %u; radio %s. Type status.\n",ROBOT_ID,radio::begin()?"ready":"off/unavailable");
  brain.react(Mood::Calm,millis());
}
void loop(){
  M5StackChan.update();uint32_t now=millis();
  int16_t x=0,y=0;bool down=M5StackChan.Display().getTouch(&x,&y);
  if(down&&y>=205&&!locked)stopMotion(); // also catches a finger dragged into stop strip
  else if(down&&!screenDown&&!locked){
    if(x<160)brain.react(brain.mood==Mood::Sleepy?Mood::Calm:Mood::Sleepy,now);
    else{brain.react(Mood::Hello,now);radio::hello(now);}
  }
  screenDown=down;
  auto& ts=M5StackChan.TouchSensor;
  if(!locked){
    if(ts.wasSwipedForward())brain.react(Mood::Curious,now);
    else if(ts.wasSwipedBackward())brain.react(Mood::Sleepy,now);
    else if(ts.wasClicked())brain.react(Mood::Happy,now);
  }
  bool received=radio::poll(now);
  if(received&&!locked){brain.react(Mood::Hello,now);Serial.println("HELLO received");} // never calls motion or replies
  for(int i=0;i<64&&Serial.available();++i){
    char c=Serial.read();
    if(c=='\r'||c=='\n'){if(!overflowed&&cmdLen){command[cmdLen]=0;runCommand(command,now);}cmdLen=0;overflowed=false;}
    else if(cmdLen<sizeof(command)-1&&!overflowed)command[cmdLen++]=c;
    else overflowed=true;
  }
#if DUET_ENABLE_MOTION
  if(armed&&!nod.active()&&elapsed(now,armedAt)>=10000)armed=false;
  if(nod.active()&&!locked)apply(nod.tick(now,M5StackChan.Motion.isMoving()));
#endif
  brain.tick(now);
  if(canvasOK&&elapsed(now,lastFrame)>=50){lastFrame=now;drawFace(now);}
  delay(5);
}

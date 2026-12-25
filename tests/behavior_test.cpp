#include "../StackChanDuet/Behavior.h"
#include <cassert>
#include <iostream>
using namespace duet;
int main(){
  Brain b; b.react(Mood::Happy,100); assert(b.face(100).mood==Mood::Happy);
  b.tick(3599);assert(b.mood==Mood::Happy);b.tick(3600);assert(b.mood==Mood::Calm);
  b.react(Mood::Sleepy,0);b.tick(9999);assert(b.mood==Mood::Sleepy);b.tick(10000);assert(b.mood==Mood::Calm);
  b.react(Mood::Calm,0);assert(!b.face(3749).blink);assert(b.face(3750).blink);assert(!b.face(4000).blink);
  b.react(Mood::Curious,0);assert(b.face(100).gaze==-7);assert(b.face(900).gaze==7);
  for(auto m:{Mood::Calm,Mood::Happy,Mood::Curious,Mood::Sleepy,Mood::Hello}){
    b.react(m,0);for(uint32_t t=0;t<5000;t+=19){auto f=b.face(t);assert(f.light.r<=45&&f.light.g<=45&&f.light.b<=45);}
  }
  b.react(Mood::Hello,UINT32_MAX-99);b.tick(100);assert(b.mood==Mood::Hello);b.tick(3400);assert(b.mood==Mood::Calm);
  Pose p=bounded({9999,-500,1000});assert(p.yaw==150&&p.pitch==350&&p.speed==200);
  p=bounded({-9999,900,0});assert(p.yaw==-150&&p.pitch==550&&p.speed==100);
  assert(inWindow(0,450)&&!inWindow(0,0)&&!inWindow(151,450));
  Nod n;auto a=n.start(100);assert(a.step==Step::Move&&a.pose.pitch==500);assert(n.start(101).step==Step::None);
  assert(n.tick(599,false).step==Step::None);assert(n.tick(600,true).step==Step::None);
  a=n.tick(601,false);assert(a.step==Step::Move&&a.pose.pitch==450);
  assert(n.tick(1101,false).step==Step::Finish&&!n.active());
  n.start(100);assert(n.tick(2600,true).step==Step::Timeout&&!n.active());
  n.start(0);n.cancel();assert(n.tick(1000,false).step==Step::None);
  n.start(UINT32_MAX-100);assert(n.tick(399,false).step==Step::Move);assert(n.tick(899,false).step==Step::Finish);
  uint8_t bytes[8];encodeHello(bytes,0x12345678,1);assert(bytes[4]==0x78&&bytes[7]==0x12);
  assert(validHello(bytes,8,0x12345678,2));assert(!validHello(bytes,8,0x12345678,1));assert(!validHello(bytes,7,0x12345678,2));
  assert(!validHello(bytes,8,0x12345679,2));assert(!validHello(nullptr,8,0x12345678,2));
  bytes[2]=2;assert(!validHello(bytes,8,0x12345678,2));bytes[2]=1;bytes[3]=3;assert(!validHello(bytes,8,0x12345678,2));
  Cooldown c;assert(c.allow(0)&&!c.allow(1499)&&c.allow(1500));
  Cooldown wrap;assert(wrap.allow(UINT32_MAX-100)&&!wrap.allow(100)&&wrap.allow(1399));
  std::cout<<"PASS: moods, animation frames, rollover, motion bounds, nod sequence/cancel/timeout, packet validation, cooldown\n";
}

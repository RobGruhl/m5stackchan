#pragma once
#include <stdint.h>
namespace duet {
enum class Mood { Calm, Happy, Curious, Sleepy, Hello };
struct RGB { uint8_t r,g,b; };
inline uint32_t elapsed(uint32_t now, uint32_t then) { return now - then; }
inline int clamp(int v, int lo, int hi) { return v<lo?lo:v>hi?hi:v; }
struct Face { Mood mood; bool blink; int gaze; int bob; RGB light; };
inline const char* label(Mood m) {
  switch(m) { case Mood::Happy:return "Happy"; case Mood::Curious:return "Curious";
    case Mood::Sleepy:return "Sleepy"; case Mood::Hello:return "Hello, friend!";
    default:return "Calm"; }
}
struct Brain {
  Mood mood=Mood::Calm; uint32_t changed=0;
  void react(Mood m,uint32_t now){mood=m;changed=now;}
  void tick(uint32_t now){
    if(mood!=Mood::Calm && elapsed(now,changed)>= (mood==Mood::Sleepy?10000u:3500u)) react(Mood::Calm,now);
  }
  Face face(uint32_t now) const {
    const uint32_t t=elapsed(now,changed), phase=t%4000;
    int p=int(t%1600); int wave=p<800?p:1600-p;
    RGB c{8,24,34};
    switch(mood){case Mood::Happy:c={45,19,5};break;case Mood::Curious:c={27,8,45};break;
      case Mood::Sleepy:c={4,8,20};break;case Mood::Hello:c={8,45,19};break;default:break;}
    int scale=45+wave*55/800;
    c={uint8_t(c.r*scale/100),uint8_t(c.g*scale/100),uint8_t(c.b*scale/100)};
    return {mood,phase>=3750, mood==Mood::Curious?(p<800?-7:7):0, wave/200-2,c};
  }
};
// Units are tenths of a degree, BSP speed is a dimensionless 0..1000.
struct Pose { int yaw,pitch,speed; };
inline Pose bounded(Pose p){return {clamp(p.yaw,-150,150),clamp(p.pitch,350,550),clamp(p.speed,100,200)};}
inline bool inWindow(int yaw,int pitch){return yaw>=-150&&yaw<=150&&pitch>=350&&pitch<=550;}
enum class Step { None, Move, Finish, Timeout };
struct Action { Step step; Pose pose; };
// One tiny nod; no queue, no automatic repetitions. Wait for completion at each stage.
struct Nod {
  int stage=0; uint32_t since=0;
  bool active()const{return stage!=0;}
  Action start(uint32_t now){if(active())return {Step::None,{}};stage=1;since=now;return {Step::Move,bounded({0,500,150})};}
  void cancel(){stage=0;}
  Action tick(uint32_t now,bool moving){
    if(!active())return {Step::None,{}};
    if(elapsed(now,since)>=2500){cancel();return {Step::Timeout,{}};}
    if(moving||elapsed(now,since)<500)return {Step::None,{}};
    if(stage==1){stage=2;since=now;return {Step::Move,bounded({0,450,150})};}
    cancel();return {Step::Finish,{}};
  }
};
// Fixed 8-byte, versioned hello. Explicit bytes avoid struct padding/endianness issues.
inline void encodeHello(uint8_t* out,uint32_t tag,uint8_t id){
  out[0]='S';out[1]='C';out[2]=1;out[3]=id;
  for(int i=0;i<4;++i)out[4+i]=uint8_t(tag>>(8*i));
}
inline bool validHello(const uint8_t* in,int n,uint32_t tag,uint8_t own){
  if(!in||n!=8||in[0]!='S'||in[1]!='C'||in[2]!=1||in[3]==own||(in[3]!=1&&in[3]!=2))return false;
  for(int i=0;i<4;++i)if(in[4+i]!=uint8_t(tag>>(8*i)))return false;
  return true;
}
struct Cooldown {
  bool used=false; uint32_t last=0;
  bool allow(uint32_t now){if(used&&elapsed(now,last)<1500)return false;used=true;last=now;return true;}
};
}

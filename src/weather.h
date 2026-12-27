#pragma once
// weather.h: one weather system for WoS City, independent of the time of day.
// 13 states; each one is a target set of parameters. The live parameters glide toward the target
// (clouds first, rain only once the sky is covered), states change at random, rarely, and only to
// plausible neighbours (clear -> clouds -> overcast -> drizzle -> rain -> downpour -> storm -> after rain -> clearing).
// Outputs drive the sky (cloud cover/darkness/speed), sun and shadows, haze/fog layers, rain, wetness, lightning.
namespace weather{
enum{Clear,LightClouds,PartlyCloudy,Overcast,Haze,MorningFog,DenseFog,Drizzle,Rain,Downpour,Thunder,Storm,AfterRain,Count};
static const char* names[Count]={"clear","light clouds","partly cloudy","overcast","haze","morning fog","dense fog",
 "drizzle","rain","downpour","thunderstorm","storm","after rain"};
struct P{float cover,dark,haze,fog,rain,wind,storm;};
static const P table[Count]={
 // cover dark  haze  fog   rain  wind  storm
 {.04f,0.f, .04f, 0.f,  0.f,  .15f, 0.f},   // clear
 {.32f,0.f, .08f, 0.f,  0.f,  .25f, 0.f},   // light clouds
 {.58f,.10f,.14f, 0.f,  0.f,  .35f, 0.f},   // partly cloudy
 {.92f,.38f,.30f, .04f, 0.f,  .40f, 0.f},   // overcast
 {.18f,0.f, .80f, 0.f,  0.f,  .08f, 0.f},   // haze
 {.22f,0.f, .40f, .55f, 0.f,  .04f, 0.f},   // morning fog
 {.62f,.15f,.50f, 1.f,  0.f,  .04f, 0.f},   // dense fog
 {.93f,.42f,.42f, .10f, .22f, .35f, 0.f},   // drizzle
 {.97f,.56f,.48f, .10f, .58f, .50f, 0.f},   // rain
 {1.f, .70f,.62f, .18f, 1.f,  .65f, 0.f},   // downpour
 {1.f, .86f,.52f, .10f, .82f, .72f, .7f},   // thunderstorm
 {1.f, .95f,.68f, .15f, 1.f,  1.f,  1.f},   // storm
 {.50f,.16f,.34f, .14f, 0.f,  .22f, 0.f}};  // after rain (the ground stays wet and dries)
static const signed char next[Count][4]={
 {LightClouds,Haze,LightClouds,MorningFog},{Clear,PartlyCloudy,Haze,PartlyCloudy},{LightClouds,Overcast,Overcast,LightClouds},
 {PartlyCloudy,Drizzle,Rain,DenseFog},{Clear,LightClouds,Clear,MorningFog},{Clear,LightClouds,DenseFog,LightClouds},
 {MorningFog,Overcast,MorningFog,Overcast},{Overcast,Rain,AfterRain,Rain},{Drizzle,Downpour,Thunder,AfterRain},
 {Rain,Thunder,Storm,Rain},{Downpour,Rain,Storm,AfterRain},{Thunder,Downpour,Thunder,Downpour},{PartlyCloudy,LightClouds,Clear,LightClouds}};
static P cur=table[Clear];static int state=Clear,forced=-1;          // forced: -1 auto, else locked state
static float wet=0,flash=0,cloudT=0,speed=1,stateLeft=420,nextBolt=8,boltT=-1;
static unsigned seed=0x1234567;
static float rnd(){seed=seed*1664525u+1013904223u;return (seed>>8)/16777216.f;}
static float overcast(){float t=std::clamp((cur.cover-.55f)/.45f,0.f,1.f);return t*t*(3-2*t);}
static void pick(float dawn){
 int n=next[state][int(rnd()*4)&3];
 if(n==MorningFog&&dawn<.5f)n=LightClouds;                          // morning fog only around sunrise
 if(n!=state){state=n;char b[64];sprintf(b,"weather: -> %s",names[n]);logLine(b);}
 stateLeft=(300+rnd()*480)*(state==Storm||state==Downpour?.6f:1.f); // 5..13 min, violent states shorter
}
// dt in game seconds; dawn: 0..1 how close we are to sunrise
static void update(float dt,float dawn){
 if(dt<=0)return;dt=std::min(dt,.25f);
 if(!seed)seed=GetTickCount()|1;
 static bool first=true;if(first){first=false;seed^=GetTickCount();}
 if(forced>=0){if(state!=forced){state=forced;char b[64];sprintf(b,"weather: set %s",names[state]);logLine(b);}}
 else if((stateLeft-=dt*speed)<=0)pick(dawn);
 const P& t=table[state];
 auto go=[&](float& v,float target,float sec){v+=(target-v)*(1-expf(-dt*speed/sec));};
 go(cur.cover,t.cover,70);go(cur.dark,t.dark,90);go(cur.haze,t.haze,80);go(cur.fog,t.fog,100);
 go(cur.wind,t.wind,60);go(cur.storm,t.storm,60);
 // rain needs a covered sky: it starts after the clouds and stops before they break up
 float allow=std::clamp((cur.cover-.78f)/.17f,0.f,1.f);go(cur.rain,std::min(t.rain,allow),t.rain>cur.rain?75.f:45.f);
 if(cur.rain<.002f&&t.rain==0)cur.rain=0;
 // surfaces: soak in a minute or two of rain, dry in several minutes (faster under sun)
 if(cur.rain>.03f)wet=std::min(1.f,wet+dt*speed*cur.rain/70);
 else wet=std::max(0.f,wet-dt*speed/(260+260*cur.cover));
 cloudT+=dt*(.5f+2.5f*cur.wind);                                    // cloud drift speeds up with wind, no jumps
 // lightning: random bolts, each a quick double flicker
 flash=0;
 if(cur.storm>.05f){
  if(boltT<0&&(nextBolt-=dt)<=0){boltT=0;nextBolt=(4+rnd()*22)/(.3f+cur.storm);}
  if(boltT>=0){boltT+=dt;float a=expf(-boltT*9),b=boltT>.13f?expf(-(boltT-.13f)*6)*.8f:0;flash=std::max(a,b)*cur.storm;if(boltT>1.2f)boltT=-1;}
 }
}
static int menuIndex(){return forced<0?0:forced+1;}                // F8: 0 auto, 1..13 states
static void setMenu(int v){forced=v<=0?-1:std::min(v-1,Count-1);if(forced<0)stateLeft=std::min(stateLeft,120.f);}
}

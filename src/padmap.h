#pragma once
// padmap.h: the pad as the player asked for it (22.12), for every pad the same: DualSense, Xbox, others. Runs on what the game is given, after the menus and the struggle took their share.
//  L3 tap = lock on an enemy, L3 held = the big spider-sense (both sat on LT); L3 + R3 = the suit (sat on L3 alone); L1 = reflex dodge on the ground, it stays the wall sprint at a wall;
//  R2 = swing only, R2 + L2 = web pull, cross + L2 = pull straight up; on the ground R2 held = fast run and L2 = pull straight up (23.12, the player asked to swap them); D-pad left = reflex dodge anywhere, as before.
namespace padmap{
static bool on=true;static void(*buzz)(int,int,int)=nullptr;static volatile bool dodge=false;static volatile int pull=0;static int zips=0;   // for dodge.h and sprint.h
static const DWORD WAITMS=80,PULSE=130;   // both sticks need not go down in the same instant
static void apply(XINPUT_GAMEPAD& g){
 fog::glyphs::hand=g;WORD b=g.wButtons;const bool l=b&XINPUT_GAMEPAD_LEFT_THUMB,r=b&XINPUT_GAMEPAD_RIGHT_THUMB;pull=0;const int b2=g.bRightTrigger;
 if(b||g.bLeftTrigger>40||g.bRightTrigger>40||abs(g.sThumbLX)>9000||abs(g.sThumbLY)>9000||abs(g.sThumbRX)>9000||abs(g.sThumbRY)>9000)fog::glyphs::padAt=GetTickCount();
 if(!on){dodge=b&XINPUT_GAMEPAD_DPAD_LEFT;return;}
{static WORD w0=0;static bool r0=false;WORD dn=b&~w0;bool rt=g.bRightTrigger>90;w0=b;BYTE* p=buzz?outline::player():nullptr;if(p){DWORD st=*(DWORD*)(p+0x244);   // what the hands do is felt at once
   if(dn&XINPUT_GAMEPAD_A&&st==1)buzz(50,95,60);if(dn&XINPUT_GAMEPAD_B)buzz(35,120,70);if(dn&XINPUT_GAMEPAD_Y)buzz(70,170,90);if(rt&&!r0&&st!=1&&st!=9)buzz(80,120,110);}r0=rt;}
 static DWORD lAt=0,rAt=0,suitTill=0,lockTill=0,camTill=0;static bool both=false,wl=false,wr=false;DWORD t=GetTickCount();
 if(l&&!wl)lAt=t;if(r&&!wr)rAt=t;
 if(l&&r&&!both){both=true;suitTill=t+PULSE;lockTill=camTill=0;}
 if(!both){if(!l&&wl&&t-lAt<WAITMS+PULSE)lockTill=lAt+WAITMS+PULSE;if(!r&&wr&&t-rAt<WAITMS+PULSE)camTill=rAt+WAITMS+PULSE;}   // a quick tap is still seen by the game
 auto before=[&](DWORD x){return (int)(x-t)>0&&x;};
 bool lock=!both&&((l&&t-lAt>=WAITMS)||(!l&&before(lockTill))),cam=!both&&((r&&t-rAt>=WAITMS)||(!r&&before(camTill)));
 if(both&&!l&&!r)both=false;wl=l;wr=r;
 g.wButtons&=~(XINPUT_GAMEPAD_LEFT_THUMB|XINPUT_GAMEPAD_RIGHT_THUMB);if(before(suitTill))g.wButtons|=XINPUT_GAMEPAD_LEFT_THUMB;if(cam)g.wButtons|=XINPUT_GAMEPAD_RIGHT_THUMB;const int l2v=g.bLeftTrigger;g.bLeftTrigger=lock?255:0;
 // R2 is the swing and nothing else: the game takes a press under a quarter of a second for the web pull, so a short one is held for it. R2 + L2 together = the pull, cross + L2 together = the pull straight up
 {static bool rw=false,lw=false,aw=false,rh=false,eat=false;static DWORD rAt=0,l2At=0,aAt=0,seq=0;static int kind=0;bool rh2=b2>(rh?35:60),l2=l2v>60,x=b&XINPUT_GAMEPAD_A;rh=rh2;BYTE* me=outline::player();const bool ground=me&&*(DWORD*)(me+0x244)==1;static bool run=false;static float y0=0;static DWORD dropAt=0,offAt=0;
  if(rh&&!rw)rAt=t;if(l2&&!lw)l2At=t;if(x&&!aw)aAt=t;int go=0;const DWORD W=190;if(!rh)run=false;else if(ground)run=true;
  if(l2&&!lw&&ground){go=2;if(buzz)buzz(90,150,110);}else if(l2&&!lw&&rh)go=1;else if(rh&&!rw&&l2&&t-l2At<W)go=1;else if(((x&&!aw)||(l2&&!lw))&&x&&l2&&t-l2At<W&&t-aAt<W)go=2;
  if(go){kind=go;eat=true;seq=rh&&rw&&t-rAt>=230&&!run?t+60:t;zips++;}   // out of a long swing: let go first
  rw=rh;lw=l2;aw=x;bool out=rh;
  if(kind){int q=(int)(t-seq);out=q>=0&&q<110;if(kind==2){g.sThumbLX=g.sThumbLY=0;g.wButtons&=~XINPUT_GAMEPAD_A;}if(q>=200)kind=0;}
  else if(eat){out=false;if(!rh&&!l2){eat=false;rAt=0;}}
  else if(!rh&&rAt&&t-rAt<320)out=true;
  // R2 pressed on the ground is the run, never the web. Held on into the air it takes the web as soon as he starts to fall, so a jump is played out first
  if(run&&!kind){float y=*(const float*)0x10F96E4;if(ground){pull=b2;out=false;dropAt=0;y0=y;offAt=t;}else{if(y>y0)dropAt=0;else if(y<y0&&!dropAt)dropAt=t;y0=y;if(t-offAt>150&&dropAt&&t-dropAt>50){run=eat=false;rAt=t;out=true;}else out=false;}}
  if(ground&&!rh&&!kind)out=false;if(kind)pull=0;g.bRightTrigger=out?255:0;
  static bool ate=false,xw=false;if(x&&!xw&&out&&!kind&&t-flightcam::swingAt<120){ate=true;rail::pushAsk=t;}xw=x;if(!x)ate=false;if(ate)g.wButtons&=~XINPUT_GAMEPAD_A;   // cross on the web: more speed, he does not let go
  }
 // L1: on his feet (1) or in a strike (9) it is the dodge; elsewhere the game's own wall sprint and nothing more
 static bool was=false,mine=false;bool lb=b&XINPUT_GAMEPAD_LEFT_SHOULDER;if(lb&&!was){BYTE* p=outline::player();DWORD st=p?*(DWORD*)(p+0x244):0;mine=st==1||st==9;}if(!lb)mine=false;was=lb;
 dodge=mine||(b&XINPUT_GAMEPAD_DPAD_LEFT);}
}

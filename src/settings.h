using SetNum=void(__cdecl*)(const char*,double);
using GetNum=double(__cdecl*)(const char*,double,bool);
static SetNum setNum;
static GetNum getNum;
static int shadow,particles,effects,mode;
static int widths[16]={1280,1600,1920,2560},heights[16]={720,900,1080,1440},nRes=4;static char resNames[420]="1280 x 720\0""1600 x 900\0""1920 x 1080\0""2560 x 1440";
// the sizes that fit this screen without stretching: its own and the usual smaller ones of the same shape (the launcher has the same list)
static void fillRes(){static bool done=false;if(done)return;done=true;DEVMODEW m={};m.dmSize=sizeof m;if(!EnumDisplaySettingsW(nullptr,ENUM_REGISTRY_SETTINGS,&m)||m.dmPelsWidth<1024)return;const int W=m.dmPelsWidth,H=m.dmPelsHeight;
 static const int c[][2]={{1024,768},{1280,720},{1280,800},{1280,960},{1366,768},{1440,900},{1600,900},{1600,1200},{1680,1050},{1920,1080},{1920,1200},{2560,1080},{2560,1440},{2560,1600},{3200,1800},{3440,1440},{3840,1080},{3840,1600},{3840,2160},{5120,1440}};
 int n=0;char* q=resNames;memset(resNames,0,sizeof resNames);auto add=[&](int w,int h){if(n==16)return;widths[n]=w;heights[n]=h;n++;q+=sprintf(q,"%d x %d",w,h)+1;};
 for(auto& r:c)if(r[0]<W&&r[1]<H&&fabsf(r[0]*H/(float)(r[1]*W)-1)<.025f)add(r[0],r[1]);add(W,H);nRes=n;}
static void readGame(){
 auto module=GetModuleHandleA("AWL.dll");
 setNum=(SetNum)GetProcAddress(module,"?SetConfigNumber@Win@Aspyr@@YAXPBDN@Z");
 getNum=(GetNum)GetProcAddress(module,"?GetConfigNumber@Win@Aspyr@@YANPBDN_N@Z");
 if(!getNum||!setNum)return;
 shadow=getNum("VideoShadows",1,false)!=0;
 particles=getNum("VideoParticles",1,false)!=0;
 effects=getNum("VideoPostProcFx",1,false)!=0;
 fillRes();int w=(int)getNum("VideoW",1280,false),h=(int)getNum("VideoH",720,false);
 for(int i=0;i<nRes;i++)if(widths[i]==w&&heights[i]==h)mode=i;
 char s[100];sprintf(s,"AWL width %d, shadows %d particles %d effects %d",w,shadow,particles,effects);logLine(s);
}
static void writeGame(int old){
 if(!getNum||!setNum)return;
 setNum("VideoShadows",shadow);setNum("VideoParticles",particles);setNum("VideoPostProcFx",effects);
 if(old!=mode){
  setNum("VideoW",widths[mode]);setNum("VideoH",heights[mode]);
  setNum("VideoDesiredW",0);setNum("VideoDesiredH",0);
 }
 logLine("AWL settings updated");
}

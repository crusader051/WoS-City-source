static int display;
static int currentDisplay;
static RECT screen;
static void placeWindow(HWND h,D3DPRESENT_PARAMETERS* p){
 if(!currentDisplay)return;
 MONITORINFO mi={};mi.cbSize=sizeof(mi);
 if(!GetMonitorInfoW(MonitorFromWindow(h,MONITOR_DEFAULTTOPRIMARY),&mi))return;
 screen=mi.rcMonitor;
 int w=screen.right-screen.left,hgt=screen.bottom-screen.top;
 bool borderless=currentDisplay==1;
 DWORD style=(borderless?WS_POPUP:WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX)|WS_VISIBLE;
 DWORD ex=GetWindowLongW(h,GWL_EXSTYLE)&~(WS_EX_CLIENTEDGE|WS_EX_WINDOWEDGE|WS_EX_TOPMOST|WS_EX_DLGMODALFRAME|WS_EX_STATICEDGE);
 SetWindowLongW(h,GWL_STYLE,style);
 SetWindowLongW(h,GWL_EXSTYLE,ex);
 RECT bounds={0,0,w,hgt};
 int x=screen.left,y=screen.top;
 if(!borderless){
  bounds.right=std::min(int(p->BackBufferWidth),w*4/5);
  bounds.bottom=std::min(int(p->BackBufferHeight),hgt*4/5);
  if(lab){bounds.right=800;bounds.bottom=450;}
  AdjustWindowRectEx(&bounds,style,FALSE,ex);
  x+=(w-(bounds.right-bounds.left))/2;y+=(hgt-(bounds.bottom-bounds.top))/2;
 }
 if(lab){x=screen.right-(bounds.right-bounds.left)-12;y=screen.top+12;}
 SetWindowPos(h,lab?HWND_BOTTOM:HWND_NOTOPMOST,x,y,bounds.right-bounds.left,bounds.bottom-bounds.top,SWP_FRAMECHANGED|SWP_SHOWWINDOW|(lab?SWP_NOACTIVATE:0));
 p->Windowed=TRUE;p->FullScreen_RefreshRateInHz=0;p->hDeviceWindow=h;
 p->PresentationInterval=(p->PresentationInterval==D3DPRESENT_INTERVAL_ONE)?D3DPRESENT_INTERVAL_ONE:D3DPRESENT_INTERVAL_IMMEDIATE;
 p->Flags&=~D3DPRESENTFLAG_LOCKABLE_BACKBUFFER;
 RECT r;GetWindowRect(h,&r);
 char info[160];sprintf(info,"Window mode %d rect %ld %ld %ld %ld, monitor %dx%d style %lx",currentDisplay,r.left,r.top,r.right,r.bottom,w,hgt,(DWORD)GetWindowLongW(h,GWL_STYLE));logLine(info);
}


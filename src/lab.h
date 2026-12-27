// Lab only. Keep DirectInput foreground-only. Let Windows process focus changes
// without sending the game's auto-pause handler a deactivation event.
static bool lab=false;
static WNDPROC previousProc;
static LRESULT CALLBACK labProc(HWND h,UINT msg,WPARAM wp,LPARAM lp){
 if(msg==WM_KILLFOCUS || (msg==WM_ACTIVATEAPP&&!wp) ||
    (msg==WM_ACTIVATE && LOWORD(wp)==WA_INACTIVE)){
  if(GetCapture()==h)ReleaseCapture();

  return DefWindowProcA(h,msg,wp,lp);
 }
 if(msg==WM_WINDOWPOSCHANGING){
  auto pos=reinterpret_cast<WINDOWPOS*>(lp);
  pos->flags|=SWP_NOACTIVATE;
 }
 return CallWindowProcA(previousProc,h,msg,wp,lp);
}
static void labInit(HWND h){
 if(!lab || previousProc)return;
 previousProc=(WNDPROC)SetWindowLongPtrA(h,GWLP_WNDPROC,(LONG_PTR)labProc);
 if(previousProc){CallWindowProcA(previousProc,h,WM_ACTIVATEAPP,TRUE,0);logLine("Lab simulation started");}
}


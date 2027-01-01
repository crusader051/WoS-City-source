// Wine + WebView2-free Windows. All I/O is on the menu thread, never the game thread.
static DWORD portable(){
 wchar_t root[MAX_PATH],exe[MAX_PATH],cmd[1024],pipeName[100],tag[80];wcscpy(root,dir);
 bool title=!_wcsicmp(PathFindFileNameW(root),L"title");if(title)PathRemoveFileSpecW(root);
 swprintf(exe,MAX_PATH,L"%ls\\portable\\electron.exe",root);
 if(GetFileAttributesW(exe)==INVALID_FILE_ATTRIBUTES){fail(10,0);return 0;}
 GUID g{};if(FAILED(CoCreateGuid(&g))){fail(21,0);return 0;}
 swprintf(tag,80,L"%ls-",title?L"title":L"pause");
 for(auto b:reinterpret_cast<const unsigned char(&)[16]>(g))swprintf(tag+wcslen(tag),3,L"%02x",b);
 swprintf(pipeName,100,L"\\\\.\\pipe\\WoS-%ls",tag);
 auto io=CreateNamedPipeW(pipeName,PIPE_ACCESS_DUPLEX|FILE_FLAG_FIRST_PIPE_INSTANCE,PIPE_TYPE_BYTE|PIPE_NOWAIT|PIPE_REJECT_REMOTE_CLIENTS,1,262144,32768,0,nullptr);
 if(io==INVALID_HANDLE_VALUE){fail(22,GetLastError());return 0;}
 swprintf(cmd,1024,L"\"%ls\" --classic-ui=%ls",exe,tag);
 STARTUPINFOW si{sizeof si};PROCESS_INFORMATION pi{};
 if(!CreateProcessW(exe,cmd,nullptr,nullptr,FALSE,0,nullptr,root,&si,&pi)){fail(23,GetLastError());CloseHandle(io);return 0;}
 CloseHandle(pi.hThread);DWORD begin=GetTickCount();bool connected=false,ready=false,ok=true;
 std::string data,msg;HWND child=nullptr;RECT prev{};say("portable pid %lu",pi.dwProcessId);
 while(ok&&IsWindow(game)&&WaitForSingleObject(pi.hProcess,12)==WAIT_TIMEOUT){
  if(!ready&&GetTickCount()-begin>7000){say("portable timeout");break;}
  if(!connected){connected=ConnectNamedPipe(io,nullptr)||GetLastError()==ERROR_PIPE_CONNECTED;if(!connected)continue;}
  DWORD n;char buf[8192];
  if(ReadFile(io,buf,sizeof buf,&n,nullptr)){data.append(buf,n);if(data.size()>65536)break;}
  else if(GetLastError()!=ERROR_NO_DATA)break;
  size_t k;
  while((k=data.find('\n'))!=std::string::npos){
    auto s=data.substr(0,k);data.erase(0,k+1);
    if(s.empty())continue;
    if(s[0]=='H'&&!child){
      HWND h=(HWND)(uintptr_t)strtoul(s.c_str()+1,nullptr,10);DWORD pid=0;GetWindowThreadProcessId(h,&pid);
      if(pid!=pi.dwProcessId){ok=false;break;}
      SetWindowLongW(h,GWL_STYLE,(GetWindowLongW(h,GWL_STYLE)&~(WS_POPUP|WS_CAPTION|WS_THICKFRAME))|WS_CHILD|WS_CLIPSIBLINGS);
      SetParent(h,game);if(GetParent(h)!=game){say("parent failed %lu",GetLastError());ok=false;break;}child=h;
    }else if(s=="Mready"&&child){ready=true;status=1;say("portable ready");}
    else if(s[0]=='M'){s.erase(0,1);EnterCriticalSection(&cs);if(inbox.size()<64)inbox.push_back(s);LeaveCriticalSection(&cs);}
  }
  if(!ready)continue;
  if(!IsWindow(child))break;
  RECT r{};GetClientRect(game,&r);
  if(want!=visible||!EqualRect(&r,&prev)){
    visible=want;prev=r;
    SetWindowPos(child,HWND_TOP,0,0,r.right,r.bottom,SWP_NOACTIVATE|SWP_FRAMECHANGED|(visible?SWP_SHOWWINDOW:SWP_HIDEWINDOW));
    if(!lab&&GetForegroundWindow()==game)SetFocus(visible?child:game);
  }
  for(int i=0;i<32;i++){
    if(msg.empty()){
      wstring w;EnterCriticalSection(&cs);if(!outbox.empty()){w.swap(outbox.front());outbox.pop_front();}LeaveCriticalSection(&cs);
      if(w.empty())break;
      int sz=WideCharToMultiByte(CP_UTF8,0,w.data(),w.size(),nullptr,0,nullptr,nullptr);
      msg.resize(sz);WideCharToMultiByte(CP_UTF8,0,w.data(),w.size(),msg.data(),sz,nullptr,nullptr);msg+='\n';
    }
    if(!WriteFile(io,msg.data(),(DWORD)msg.size(),&n,nullptr)){ok=false;break;}if(!n)break;msg.erase(0,n);
  }
 }
 if(child&&IsWindow(child))ShowWindowAsync(child,SW_HIDE);
 CloseHandle(io);CloseHandle(pi.hProcess);if(IsWindow(game))fail(24,0);return 0;
}

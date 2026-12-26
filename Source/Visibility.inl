bool sysDark(){
 DWORD light=1,len=sizeof(light);RegGetValueW(HKEY_CURRENT_USER,L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",L"SystemUsesLightTheme",RRF_RT_REG_DWORD,nullptr,&light,&len);return !light;
}
// A maximized window can have an invisible resize border extending over the
// taskbar. Use the visible DWM bounds and ignore transient shell surfaces.
HWND fullscreen(HMONITOR mon){
 HWND h=GetForegroundWindow();if(!h||h==bar||!IsWindowVisible(h)||IsIconic(h))return nullptr;
 LONG_PTR style=GetWindowLongPtrW(h,GWL_STYLE);
 if(IsZoomed(h)&&(style&WS_CAPTION)==WS_CAPTION)return nullptr;
 LONG_PTR ex=GetWindowLongPtrW(h,GWL_EXSTYLE);
 if(ex&(WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE))return nullptr;
 wchar_t cls[96]{};GetClassNameW(h,cls,96);
 for(auto c:{L"Progman",L"WorkerW",L"Shell_TrayWnd",L"Shell_SecondaryTrayWnd",L"MultitaskingViewFrame",L"XamlExplorerHostIslandWindow",L"Windows.UI.Core.CoreWindow",L"#32768",L"TaskSwitcherWnd"})
   if(!_wcsicmp(cls,c))return nullptr;
 DWORD cloaked=0;DwmGetWindowAttribute(h,DWMWA_CLOAKED,&cloaked,sizeof(cloaked));
 if(cloaked)return nullptr;
 RECT r{};if(FAILED(DwmGetWindowAttribute(h,DWMWA_EXTENDED_FRAME_BOUNDS,&r,sizeof(r)))&&!GetWindowRect(h,&r))return nullptr;
 MONITORINFO mi{sizeof(mi)};GetMonitorInfoW(mon,&mi);auto m=mi.rcMonitor;
 return r.left<=m.left&&r.top<=m.top&&r.right>=m.right&&r.bottom>=m.bottom?h:nullptr;
}
struct Gate{
 HWND candidate=nullptr;ULONGLONG since=0;bool blocked=false;
 bool update(HWND h,ULONGLONG now){
   if(h!=candidate){candidate=h;since=now;}
   if(!candidate)blocked=false;else if(now-since>=380)blocked=true;
   return blocked;
 }
} screenGate;
constexpr UINT FOCUS_CHANGE=WM_APP+16;
void CALLBACK focusChanged(HWINEVENTHOOK,DWORD,HWND,LONG,LONG,DWORD,DWORD){
 if(!exiting&&bar)PostMessageW(bar,FOCUS_CHANGE,0,0);
}
HWINEVENTHOOK watcher=nullptr;
bool steadyFullscreen(HMONITOR mon){
 auto h=fullscreen(mon);auto now=GetTickCount64();
 if(h!=screenGate.candidate){
   KillTimer(bar,3);if(h)SetTimer(bar,3,400,nullptr);
 }
 return screenGate.update(h,now);
}
// Idle is a temporary presentation; never write into the user's mode or dimensions.
struct IdleState{
 ULONGLONG since=0;
 int decide(bool play,bool error,int pref,ULONGLONG now){
  if(play||error||pref==2){since=0;return 2;}
  if(!since)since=now;
  return now-since<1800?2:pref;
 }
} inactivity;
void checkIdle(){
 auto prior=inactivity.since;
 int next=inactivity.decide(song.play,!song.error.empty(),cfg.idle,GetTickCount64());
 if(!prior&&inactivity.since)SetTimer(bar,4,1820,nullptr);
 if(!inactivity.since&&prior)KillTimer(bar,4);
 bool compact=next==1;
 if(compact!=idleMini){
   if(!idleHidden&&next!=0)animate();else finishMotion();
   over=0;idleMini=compact;
 }
 idleHidden=next==0;
}


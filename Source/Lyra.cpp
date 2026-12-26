// Lyra / 知音栏 1.3 - Windows x64
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>
#include <dwmapi.h>
#pragma comment(lib,"dwmapi.lib")
#include <objidl.h>
#include <mmdeviceapi.h>
#include <audiopolicy.h>
#include <endpointvolume.h>
#pragma comment(lib,"ole32.lib")
#include <shellapi.h>
#include <gdiplus.h>
#include <shlwapi.h>
#include <winhttp.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Storage.Streams.h>
#include <winrt/Windows.Media.Control.h>
#include <winrt/Windows.Data.Json.h>
#include <array>
#include <algorithm>
#include <atomic>
#include <mutex>
#include <memory>
#include <string>
#include <vector>
#include <fstream>
#include <cmath>
#include <cstdio>
#include <cwctype>
#include <filesystem>
#include <thread>
using namespace std;
using namespace winrt::Windows::Media::Control;
using namespace winrt::Windows::Storage::Streams;
using Session=GlobalSystemMediaTransportControlsSession;
using Manager=GlobalSystemMediaTransportControlsSessionManager;
using Lines=vector<pair<long long,wstring>>;
using Bytes=vector<unsigned char>;
using namespace Gdiplus;
constexpr UINT CHANGED=WM_APP+1, TRAY=WM_APP+2, LYRICS=WM_APP+3;
HWND bar; wstring dir,ini;
wstring low(wstring x){for(auto&c:x)c=(wchar_t)towlower(c);return x;}
bool apple(const wstring&s){auto x=low(s);return x.find(L"applemusic")!=wstring::npos||x.find(L"apple music")!=wstring::npos;}
wstring get(const wchar_t*k,const wchar_t*d=L""){wchar_t v[1024]{};GetPrivateProfileStringW(L"Lyra",k,d,v,1024,ini.c_str());return v;}
void put(const wchar_t*k,wstring v){WritePrivateProfileStringW(L"Lyra",k,v.c_str(),ini.c_str());}
int opt(const wchar_t*k,int d,int maxV){return clamp((int)GetPrivateProfileIntW(L"Lyra",k,d,ini.c_str()),0,maxV);}
struct Settings{int mode=1,theme=0,size=1,lyrics=0,align=0,online=0,idle=1,offset=0,fullHide=1;
int opacity=55;int radius=11;int buttons=1;int cover=1;int album=1;int progress=1;int accent=0;int font=0;int bold=1;int motion=1;int extra=0;int rim=1;
void read(){
opacity=opt(L"opacity",55,100);
radius=opt(L"radius",11,22);
buttons=opt(L"buttons",1,1);
cover=opt(L"cover",1,1);
album=opt(L"album",1,1);
progress=opt(L"progress",1,2);
accent=opt(L"accent",0,4);
font=opt(L"font",0,3);
bold=opt(L"bold",1,1);
motion=opt(L"motion",1,2);
extra=opt(L"extra",0,140);
rim=opt(L"rim",1,1);
mode=opt(L"Mode",1,2);theme=opt(L"Theme",0,2);size=opt(L"Size",1,2);lyrics=opt(L"Lyrics",0,2);align=opt(L"Side",0,1);online=opt(L"Online",0,1);idle=opt(L"IdleMode",opt(L"ShowIdle",1,1),2);fullHide=opt(L"HideFull",1,1);offset=opt(L"Inset",0,1000);}
void save(){
put(L"opacity",to_wstring(opacity));
put(L"radius",to_wstring(radius));
put(L"buttons",to_wstring(buttons));
put(L"cover",to_wstring(cover));
put(L"album",to_wstring(album));
put(L"progress",to_wstring(progress));
put(L"accent",to_wstring(accent));
put(L"font",to_wstring(font));
put(L"bold",to_wstring(bold));
put(L"motion",to_wstring(motion));
put(L"extra",to_wstring(extra));
put(L"rim",to_wstring(rim));
put(L"Mode",to_wstring(mode));put(L"Theme",to_wstring(theme));put(L"Size",to_wstring(size));put(L"Lyrics",to_wstring(lyrics));put(L"Side",to_wstring(align));put(L"Online",to_wstring(online));put(L"IdleMode",to_wstring(idle));put(L"HideFull",to_wstring(fullHide));put(L"Inset",to_wstring(offset));}} cfg;
// State crosses threads as snapshots. Only the media worker touches SMTC sessions.
struct Track{wstring id,title,artist,album,error; bool play=false,basic=false; long long pos=0,dur=0; ULONGLONG stamp=0;vector<wstring> apps;shared_ptr<Bytes> image;
long long now()const{auto t=pos+(play?(long long)(GetTickCount64()-stamp):0);return dur>0?clamp(t,0LL,dur):max(0LL,t);}
wstring key()const{return id+L"\n"+title+L"\n"+artist+L"\n"+album;}} song,pending;
mutex guard;wstring source=L"@auto";atomic<int> command{0},dirty{1}; HANDLE signalEvent; atomic<bool> exiting{false};
void notify(int n=1){dirty.fetch_or(n);SetEvent(signalEvent);}
auto allChanged=[](auto const&,auto const&)noexcept{notify();};
auto timeChanged=[](auto const&,auto const&)noexcept{notify(2);};
shared_ptr<Bytes> cover(const IRandomAccessStreamReference& ref){
 if(!ref)return {};
 auto r=ref.OpenReadAsync().get();auto n=r.Size();if(n==0||n>6000000)return {};
 DataReader dr(r.GetInputStreamAt(0));auto b=make_shared<Bytes>((size_t)n);
 if(dr.LoadAsync((unsigned)n).get()!=n)return {};dr.ReadBytes(*b);return b;
}
void publish(Track const&t){{lock_guard lk(guard);pending=t;}PostMessageW(bar,CHANGED,0,0);}
#include "ArtSync.inl"
int mediaLoop(){
 Manager m=Manager::RequestAsync().get();
 auto ev1=m.SessionsChanged(winrt::auto_revoke,allChanged);auto ev2=m.CurrentSessionChanged(winrt::auto_revoke,allChanged);
 Session s{nullptr};Session::MediaPropertiesChanged_revoker em;vector<Session::PlaybackInfoChanged_revoker> states;vector<Session> watching;LevelProbe levels;Session::TimelinePropertiesChanged_revoker et;
 Track t;ArtSync artSync;ULONGLONG probe=0;int ticks=0;notify();
 while(!exiting){
 auto deadline=artSync.due;if(levels.next&&(!deadline||levels.next<deadline))deadline=levels.next;
 if(probe&&(!deadline||probe<deadline))deadline=probe;
 auto start=GetTickCount64();
 DWORD wait=deadline?DWORD(min(15000ULL,deadline<=start?0ULL:deadline-start)):15000;
 auto result=WaitForSingleObject(signalEvent,wait); if(exiting)break;
 int changes=dirty.exchange(0);int cmd=command.exchange(0);
 auto tick=GetTickCount64();
 if(levels.next&&levels.next<=tick)changes|=4;
 if(probe&&probe<=tick){changes|=1;probe=0;}
 if(artSync.due&&artSync.due<=tick)changes|=1;
 if(!changes&&result==WAIT_TIMEOUT)changes|=(++ticks%4==0?1:4);
 if(cmd==1||cmd==3)probe=tick+260;
 if(changes&5||!s){
 Route r=routing();
 auto current=m.GetCurrentSession();vector<Session> live;array<bool,6> represented{};Choice choice;
 vector<wstring> names;
 for(auto const& a:m.GetSessions()){
  try{
   wstring id(a.SourceAppUserModelId());auto info=a.GetPlaybackInfo();if(!info)continue;
   auto status=info.PlaybackStatus();
   if(status==GlobalSystemMediaTransportControlsSessionPlaybackStatus::Closed)continue;
   bool playing=status==GlobalSystemMediaTransportControlsSessionPlaybackStatus::Playing;
   choice.add(r,(int)live.size(),id,playing,a==current,a==s);
   live.push_back(a);
   if(playing)represented[groupOf(id)]=true;
   if(find(names.begin(),names.end(),id)==names.end())names.push_back(id);
  }catch(...){}
 }
 bool rebuild=live.size()!=watching.size();
 if(!rebuild)for(size_t i=0;i<live.size();i++)if(live[i]!=watching[i]){rebuild=true;break;}
 if(rebuild){
  states.clear();watching=live;
  for(auto const& a:watching)try{states.emplace_back(a.PlaybackInfoChanged(winrt::auto_revoke,rankingChanged));}catch(...){}
 }
 // No meter wakeups if the highest priority player already owns playback.
 bool probeAudio=r.meter&&!r.id.empty()&&choice.best>=16&&(r.id==L"@auto"||(groupOf(r.id)>=1&&groupOf(r.id)<=3));
 if(probeAudio){
  if(tick>=levels.next)levels.scan(tick);
  for(int g=1;g<=3;g++){
    auto &a=levels.active[g];if(represented[g]||a.id.empty()||tick-a.heard>3400)continue;
    if(find(names.begin(),names.end(),a.id)==names.end())names.push_back(a.id);
    choice.add(r,10000+g,a.id,true,false,false,true);
  }
 }else levels.next=0;
 t.apps=move(names);
 Session found{nullptr};
 if(choice.selected>=0&&choice.selected<10000)found=live[choice.selected];
 bool switched=s!=found;
 if(switched){
   em.revoke();et.revoke();s=found;
   if(s){em=s.MediaPropertiesChanged(winrt::auto_revoke,allChanged);et=s.TimelinePropertiesChanged(winrt::auto_revoke,timeChanged);}
 }
 if(!s){
   artSync={};auto apps=move(t.apps);t={};t.apps=move(apps);
   if(choice.selected>=10000){int g=choice.selected-10000;t.id=levels.active[g].id;t.basic=true;t.play=true;
    t.title=groupName(g);t.artist=L"正在播放音频";t.stamp=tick;}
   publish(t);continue;
 }
 if(switched||changes&1||t.title.empty()){
auto p=s.TryGetMediaPropertiesAsync().get();
 if(!p){probe=GetTickCount64()+1800;t.title.clear();t.artist.clear();t.album.clear();t.image.reset();t.id=s.SourceAppUserModelId();t.basic=false;artSync={};}else{
 t.basic=false;t.id=s.SourceAppUserModelId();t.title=p.Title();t.artist=p.Artist();t.album=p.AlbumTitle();if(t.artist.empty())t.artist=p.AlbumArtist();
 artSync.change(t,GetTickCount64());
 shared_ptr<Bytes> photo;try{photo=cover(p.Thumbnail());}catch(...){}
 if(dirty.load()&1){if(cmd){int empty=0;command.compare_exchange_strong(empty,cmd);}continue;}
 artSync.consider(t,move(photo),GetTickCount64());}
 }
 }
 if(!s)continue;
 if(cmd)try{bool intended;{lock_guard lk(guard);intended=pending.id==t.id&&!pending.basic;}if(!intended)cmd=0;if(cmd==1)s.TrySkipPreviousAsync().get();else if(cmd==2)s.TryTogglePlayPauseAsync().get();else if(cmd==3)s.TrySkipNextAsync().get();}catch(...){}
 auto info=s.GetPlaybackInfo();t.play=info&&info.PlaybackStatus()==GlobalSystemMediaTransportControlsSessionPlaybackStatus::Playing;
 t.dur=0;t.pos=0;
 try{auto a=s.GetTimelineProperties();if(a){t.dur=(a.EndTime()-a.StartTime()).count()/10000;
 t.pos=max(0LL,(long long)(a.Position()-a.StartTime()).count()/10000);
 if(t.play&&a.LastUpdatedTime().time_since_epoch().count()>0){
 auto lag=(winrt::clock::now()-a.LastUpdatedTime()).count()/10000;
 if(lag>0&&lag<86400000&&(t.dur<=0||lag+t.pos<=t.dur+1000))t.pos+=lag;}}}catch(...){t.dur=0;t.pos=0;}
 t.stamp=GetTickCount64();
 // Keep the last coherent snapshot for at most 210 ms, so normal switches
 // can present title and cover together without a flash of placeholder art.
 if(!t.image&&artSync.last&&t.stamp-artSync.began<210&&artSync.due) {
   artSync.due=min(artSync.due,artSync.began+210);
   continue;
 }
 if(!(dirty.load()&1))publish(t);
 }return 0;
}
void media(){winrt::init_apartment();while(!exiting){
 try{mediaLoop();}catch(...){Track t;t.error=L"媒体服务暂不可用";try{throw;}catch(winrt::hresult_error const&e){wchar_t buf[28];swprintf_s(buf,L"  %08X",(unsigned)e.code());t.error+=buf;}catch(...){}publish(t);WaitForSingleObject(signalEvent,7000);}
}winrt::uninit_apartment();}
// UTF-8 LRC with optional offsets and multiple time tags per line.
Lines parse(wstring text){
 Lines list;size_t k=0;long long offset=0;
 while(k<text.size()&&list.size()<12000){auto e=text.find(L'\n',k);wstring row=text.substr(k,e-k);k=e==wstring::npos?text.size():e+1;
 if(!row.empty()&&row.back()==L'\r')row.pop_back();if(!row.empty()&&row[0]==0xfeff)row.erase(0,1);
 if(row.starts_with(L"[offset:")){offset=clamp(_wtoi(row.c_str()+8),-60000,60000);continue;}
 size_t i=0;vector<long long> times;
 while(i<row.size()&&row[i]==L'['&&times.size()<32){
 auto end=row.find(L']',i);if(end==wstring::npos)break;
 int mm=0,ss=0,n=0;if(swscanf_s(row.c_str()+i,L"[%4d:%2d",&mm,&ss)!=2||mm<0||ss<0||ss>59)break;
 auto dot=row.find(L'.',i);if(dot<end){int mult=100;for(auto j=dot+1;j<end&&mult;j++,mult/=10)if(iswdigit(row[j]))n+=(row[j]-48)*mult;}
 times.push_back(mm*60000LL+ss*1000+n);i=end+1;}
 while(i<row.size()&&iswspace(row[i]))i++;
 for(auto t:times)list.emplace_back(t,row.substr(i,512));
 }for(auto&v:list)v.first-=offset;
 stable_sort(list.begin(),list.end(),[](auto&a,auto&b){return a.first<b.first;});return list;
}
wstring clean(wstring s){for(auto& c:s)if(c<32||wcschr(L"<>:\"/\\|?*",c))c=L'_';return s;}
Lines local(const wstring&name){
 if(name.empty()||name.size()>225)return {};
 ifstream f(filesystem::path(dir+L"Lyrics\\"+clean(name)+L".lrc"),ios::binary|ios::ate);if(!f||f.tellg()<=0||f.tellg()>1048576)return {};
 string data((size_t)f.tellg(),0);f.seekg(0);f.read(data.data(),data.size());return parse(wstring(winrt::to_hstring(data)));
}
wstring encode(wstring const&s){wstring x;for(unsigned char c:winrt::to_string(s)){if(isalnum(c)||c=='-'||c=='_'||c=='.'||c=='~')x+=c;else{wchar_t buf[4];swprintf_s(buf,L"%%%02X",c);x+=buf;}}return x;}
struct Http{HINTERNET h;~Http(){if(h)WinHttpCloseHandle(h);}};
// Explicit opt-in only. No cookie storage, no automatic redirects, no disk cache.
Lines online(Track const&t){
 wstring q=L"/api/get?artist_name="+encode(t.artist)+L"&track_name="+encode(t.title);
 if(t.dur>0)q+=L"&duration="+to_wstring((t.dur+500)/1000);if(!t.album.empty())q+=L"&album_name="+encode(t.album);
 Http h{WinHttpOpen(L"LyraTaskbar/1.0 (Windows personal music widget)",WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,nullptr,nullptr,0)};if(!h.h)return {};
 WinHttpSetTimeouts(h.h,3500,3500,3500,4500);Http c{WinHttpConnect(h.h,L"lrclib.net",443,0)};if(!c.h)return {};
 Http r{WinHttpOpenRequest(c.h,L"GET",q.c_str(),nullptr,nullptr,nullptr,WINHTTP_FLAG_SECURE)};if(!r.h)return {};
 DWORD no=WINHTTP_DISABLE_REDIRECTS|WINHTTP_DISABLE_COOKIES;WinHttpSetOption(r.h,WINHTTP_OPTION_DISABLE_FEATURE,&no,sizeof(no));
 if(!WinHttpSendRequest(r.h,nullptr,0,nullptr,0,0,0)||!WinHttpReceiveResponse(r.h,nullptr))return {};
 DWORD status=0,len=sizeof(status);if(!WinHttpQueryHeaders(r.h,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,nullptr,&status,&len,nullptr)||status!=200)return {};
 string body;char buf[4096];DWORD n=0;while(WinHttpReadData(r.h,buf,sizeof(buf),&n)&&n){body.append(buf,n);if(body.size()>1048576)return {};}
 auto obj=winrt::Windows::Data::Json::JsonObject::Parse(winrt::to_hstring(body));
 return parse(wstring(obj.GetNamedString(L"syncedLyrics",L"")));
}
Lines lines;unsigned serial=0;bool fetching=false;
void requestLyrics(){
 lines.clear();fetching=false;auto id=++serial;if(!cfg.lyrics||song.title.empty()||song.basic)return;
 try{lines=local(song.artist+L" - "+song.title);if(lines.empty())lines=local(song.title);}catch(...){}
 if(!lines.empty()||!cfg.online||song.artist.empty()||groupOf(song.id)==2||groupOf(song.id)==3||groupOf(song.id)==4)return;
 fetching=true;thread([id,t=song](){auto l=make_unique<Lines>();try{winrt::init_apartment();*l=online(t);winrt::uninit_apartment();}catch(...){}
 if(!exiting&&PostMessageW(bar,LYRICS,id,(LPARAM)l.get()))l.release();}).detach();
}
wstring lyricAt(long long ms){auto it=upper_bound(lines.begin(),lines.end(),ms,[](long long p,const auto& l){return p<l.first;});return it==lines.begin()?L"":prev(it)->second;}

#include "Paint.inl"
#include "Visibility.inl"
bool taskVisible=true;
HWND settings=nullptr;
void openSettings();
void arrange(){
 if(smoke)return;
 checkIdle();
 HWND tb=FindWindowW(L"Shell_TrayWnd",nullptr);RECT r{};
 if(!tb||!GetWindowRect(tb,&r))return;
 auto mon=MonitorFromWindow(tb,MONITOR_DEFAULTTOPRIMARY);MONITORINFO mi{sizeof(mi)};GetMonitorInfoW(mon,&mi);
 scale=GetDpiForWindow(tb)/96.f;if(scale<1)scale=1;
 bool wasAnimating=animAt!=0;
 int h=min((int)(r.bottom-r.top)-px(2),px(52)),w=animatedWidth(px(preferredWidth()));
 bool visible=!hidden&&!idleHidden&&h>=px(28)&&r.top<mi.rcMonitor.bottom-px(12)&&(!cfg.fullHide||!steadyFullscreen(mon));
 if(!visible){finishMotion();if(IsWindowVisible(bar))ShowWindow(bar,SW_HIDE);taskVisible=false;return;}
 RECT tray{};int end=r.right-px(235);
 if(HWND t=FindWindowExW(tb,nullptr,L"TrayNotifyWnd",nullptr);t&&GetWindowRect(t,&tray)&&tray.left>r.left)end=tray.left;
 int left=cfg.align?end-w-px(7+cfg.offset):r.left+px(7+cfg.offset);
 left=clamp(left,(int)r.left,max((int)r.left,(int)r.right-w));
 int top=r.top+(r.bottom-r.top-h)/2;
 RECT cur{};GetWindowRect(bar,&cur);bool resized=W!=w||H!=h;
 if(resized)resizeBuffer(w,h);
 POINT probe{left+w/2,top+h/2};
 bool underShell=GetAncestor(WindowFromPoint(probe),GA_ROOT)==tb;
 // Move and resize atomically with the new pixels, never stretch the previous frame.
 POINT dest{left,top};
 if(resized||animAt||!taskVisible||cur.left!=left||cur.top!=top||!IsWindowVisible(bar)||wasAnimating)present(&dest);
 if(underShell||!IsWindowVisible(bar)||!(GetWindowLongPtrW(bar,GWL_EXSTYLE)&WS_EX_TOPMOST))
   SetWindowPos(bar,HWND_TOPMOST,0,0,0,0,SWP_NOACTIVATE|SWP_NOSIZE|SWP_NOMOVE|SWP_NOOWNERZORDER|SWP_SHOWWINDOW);
 taskVisible=true;
}
void redraw(){if(taskVisible)present();}
void refresh(){dark=cfg.theme?cfg.theme==2:sysDark();if(settings){BOOL useDark=dark;DwmSetWindowAttribute(settings,DWMWA_USE_IMMERSIVE_DARK_MODE,&useDark,sizeof(useDark));}arrange();redraw();}

void play(int n){if(!song.id.empty()&&!song.basic){command.store(n);SetEvent(signalEvent);}}
void item(HMENU h,int id,wstring name,bool check=false,bool enabled=true){AppendMenuW(h,MF_STRING|(check?MF_CHECKED:0)|(enabled?0:MF_GRAYED),id,name.c_str());}
void sep(HMENU h){AppendMenuW(h,MF_SEPARATOR,0,nullptr);}
HMENU sub(HMENU h,const wchar_t*s){auto m=CreatePopupMenu();AppendMenuW(h,MF_POPUP,(UINT_PTR)m,s);return m;}
wstring sourceName(wstring a){
 if(a.empty())return L"跟随 Windows";if(a==L"@auto")return L"按优先顺序";if(groupOf(a)<4)return groupName(groupOf(a));
 auto p=a.find(L'_');if(p!=wstring::npos&&a.find(L'!')!=wstring::npos)a.resize(p);
 if(a.size()>48)a.resize(48);replace(a.begin(),a.end(),L'&',L'＋');return a;
}
#include "Settings.inl"
void popup(POINT pt){
 auto root=CreatePopupMenu(); auto apps=song.apps;
 if(!song.title.empty()){
 auto s=song.title.substr(0,64);replace(s.begin(),s.end(),L'&',L'＋');item(root,0,s,false,false);
 auto details=song.artist+(song.album.empty()?L"":L" · "+song.album);replace(details.begin(),details.end(),L'&',L'＋');
 if(!details.empty())item(root,0,details.substr(0,84),false,false);sep(root);}
 bool active=!song.id.empty()&&!song.basic;
 item(root,1,L"上一首",false,active);item(root,2,song.play?L"暂停":L"播放",false,active);item(root,3,L"下一首",false,active);sep(root);
 auto modes=sub(root,L"显示模式");item(modes,10,L"迷你　封面与信息",cfg.mode==0);item(modes,11,L"常规　标准宽度",cfg.mode==1);item(modes,12,L"完整　加宽显示",cfg.mode==2);
 auto sources=sub(root,(L"播放来源　"+sourceName(source)).c_str());
 item(sources,22,L"按优先顺序",source==L"@auto");item(sources,23,L"调整优先顺序…");item(sources,20,L"仅 Apple Music",source==L"@apple");item(sources,21,L"跟随 Windows",source.empty());
 for(int i=0;i<(int)apps.size()&&i<200;i++)if(!apple(apps[i]))item(sources,100+i,sourceName(apps[i]),source==apps[i]);
 auto ly=sub(root,L"歌词与信息");item(ly,30,L"歌名 / 歌手 · 专辑",cfg.lyrics==0);item(ly,31,L"歌词 / 歌名 · 歌手",cfg.lyrics==1);item(ly,32,L"歌名 / 歌词",cfg.lyrics==2);
 sep(ly);item(ly,33,L"打开本地歌词文件夹");item(ly,34,L"允许在线匹配（LRCLIB）",cfg.online);item(ly,35,L"重新加载歌词");
 if(cfg.lyrics)item(ly,0,fetching?L"正在匹配…":lines.empty()?L"暂无同步歌词，显示歌曲信息":L"同步歌词已就绪",false,false);
 auto look=sub(root,L"字号与配色");item(look,40,L"标准",cfg.size==0);item(look,41,L"大",cfg.size==1);item(look,42,L"特大",cfg.size==2);
 sep(look);item(look,43,L"跟随系统",!cfg.theme);item(look,44,L"浅色",cfg.theme==1);item(look,45,L"深色",cfg.theme==2);
 auto pos=sub(root,L"任务栏位置");item(pos,50,L"左侧",!cfg.align);item(pos,51,L"通知区域旁",cfg.align);sep(pos);
 item(pos,52,L"向内移 24 像素");item(pos,53,L"向外移 24 像素");item(pos,54,L"恢复默认间距");sep(pos);auto emptyMenu=sub(pos,L"无播放时");
 item(emptyMenu,55,L"隐藏任务栏组件",cfg.idle==0);item(emptyMenu,56,L"迷你 CD · 暂无播放",cfg.idle==1);item(emptyMenu,57,L"保留当前布局",cfg.idle==2);
 item(pos,58,L"全屏时自动隐藏",cfg.fullHide);
 sep(root);item(root,59,L"打开设置…");item(root,60,hidden?L"显示知音栏":L"临时隐藏");item(root,61,L"退出知音栏");
 SetForegroundWindow(bar);int n=TrackPopupMenu(root,TPM_RETURNCMD|TPM_RIGHTBUTTON,pt.x,pt.y,0,bar,nullptr);DestroyMenu(root);PostMessageW(bar,WM_NULL,0,0);
 if(!n)return;
 if(n<=3){play(n);return;}
 if(n==59){openSettings();return;}
 if(n>=10&&n<=12){animate();cfg.mode=n-10;}
 if(n==23){prefs::page=4;openSettings();if(settings)InvalidateRect(settings,nullptr,FALSE);return;}
 if(n==20||n==21||n==22||n>=100){
 wstring wanted=n==22?L"@auto":n==20?L"@apple":n==21?L"":apps.at(n-100);
 {lock_guard lk(guard);source=wanted;}put(L"Source13",wanted.empty()?L"@system":wanted);notify();}
 if(n>=30&&n<=32){cfg.lyrics=n-30;requestLyrics();}
 if(n==33){wstring path=dir+L"Lyrics";CreateDirectoryW(path.c_str(),nullptr);ShellExecuteW(nullptr,L"open",path.c_str(),nullptr,nullptr,SW_SHOWNORMAL);}
 if(n==34){if(cfg.online)cfg.online=0;else if(MessageBoxW(bar,L"仅在显示歌词且没有本地匹配时，向 lrclib.net 发送歌名、歌手、专辑和时长以查询同步歌词。是否允许？",L"知音栏 · 在线歌词",MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON2)==IDYES){cfg.online=1;if(!cfg.lyrics)cfg.lyrics=2;}requestLyrics();}
 if(n==35)requestLyrics();
 if(n>=30&&n<=35)SetTimer(bar,1,song.play?(cfg.lyrics?400:1000):1800,nullptr);
 if(n>=40&&n<=42)cfg.size=n-40;
 if(n>=43&&n<=45)cfg.theme=n-43;
 if(n==50||n==51){cfg.align=n-50;cfg.offset=0;}
 if(n==52)cfg.offset=min(1000,cfg.offset+24);if(n==53)cfg.offset=max(0,cfg.offset-24);if(n==54)cfg.offset=0;
 if(n>=55&&n<=57){cfg.idle=n-55;hidden=false;}if(n==58)cfg.fullHide=!cfg.fullHide;if(n==60)hidden=!hidden;
 if(n==61){DestroyWindow(bar);return;}
 if(settings)InvalidateRect(settings,nullptr,FALSE);
 cfg.save();over=0;refresh();
}
void tray(DWORD op){NOTIFYICONDATAW d{sizeof(d)};d.hWnd=bar;d.uID=17;d.uCallbackMessage=TRAY;d.uFlags=NIF_ICON|NIF_MESSAGE|NIF_TIP;
 d.hIcon=LoadIconW(GetModuleHandleW(nullptr),MAKEINTRESOURCEW(101));wcscpy_s(d.szTip,L"知音栏 · Lyra　右键设置");Shell_NotifyIconW(op,&d);}
// Only set the owner of our own WS_POPUP. No Explorer process or taskbar styles are changed.
void linkTaskbar(HWND tb=nullptr){
 if(!tb){if(smoke)return;tb=FindWindowW(L"Shell_TrayWnd",nullptr);}
 if(tb&&GetWindow(bar,GW_OWNER)!=tb)SetWindowLongPtrW(bar,GWLP_HWNDPARENT,(LONG_PTR)tb);
}
UINT resetMsg;
LRESULT CALLBACK wnd(HWND h,UINT u,WPARAM w,LPARAM l){
 if(u==WM_TIMER && w==5 && smoke){DestroyWindow(h);return 0;}
 if(resetMsg&&u==resetMsg){linkTaskbar();tray(NIM_ADD);refresh();return 0;}
 switch(u){
 case WM_PAINT:{PAINTSTRUCT ps{};BeginPaint(h,&ps);EndPaint(h,&ps);return 0;}
 case WM_ERASEBKGND:return 1;
 case WM_MOUSEACTIVATE:return MA_NOACTIVATE;
 case WM_RBUTTONUP:{POINT pt;GetCursorPos(&pt);popup(pt);return 0;}
 case WM_LBUTTONUP: {int n=hit(LOWORD(l),HIWORD(l));if(n==5){if(!song.id.empty()&&!song.basic)play(2);else openSettings();return 0;}if(n==4){animate();cfg.mode=(cfg.mode+1)%3;put(L"Mode",to_wstring(cfg.mode));over=0;refresh();if(settings)InvalidateRect(settings,nullptr,FALSE);}else if(n>0)play(n);return 0;}
 case WM_MBUTTONUP:play(3);return 0;
 case WM_MOUSEMOVE:{int v=hit(LOWORD(l),HIWORD(l));if(over!=v){if(!over){TRACKMOUSEEVENT e{sizeof(e),TME_LEAVE,h,0};TrackMouseEvent(&e);}over=v;redraw();}return 0;}
 case WM_MOUSELEAVE:over=0;redraw();return 0;
 case TRAY:if(l==WM_RBUTTONUP){POINT pt;GetCursorPos(&pt);popup(pt);}else if(l==WM_LBUTTONUP){hidden=!hidden;refresh();}return 0;
 case FOCUS_CHANGE:arrange();SetTimer(bar,6,90,nullptr);return 0;
 case WM_SHOWWINDOW:if(!w&&!smoke&&taskVisible)SetTimer(bar,6,90,nullptr);break;
 case WM_TIMER:if(w==3||w==4||w==6){KillTimer(h,w);arrange();return 0;}if(w==2){if(animAt)arrange();return 0;}if(smoke){paint();return 0;}arrange();if(song.play&&!song.basic&&taskVisible)redraw();return 0;
 case WM_DISPLAYCHANGE:case WM_SETTINGCHANGE:case WM_THEMECHANGED:case WM_DPICHANGED:if(bar&&mem)refresh();return 0;
 case CHANGED:{Track next;{lock_guard lk(guard);next=pending;}
 bool change=next.key()!=song.key(),newArt=next.image!=song.image;
 bool diff=change||newArt||song.play!=next.play||song.error!=next.error||song.dur!=next.dur||abs(song.now()-next.now())>500;
 song=move(next);if(change&&!smoke)requestLyrics();if(settings&&(change||diff))InvalidateRect(settings,nullptr,FALSE);if(newArt)loadArt();
 if(diff){SetTimer(h,1,song.play?(cfg.lyrics?400:1000):1800,nullptr);arrange();redraw();}return 0;}
 case LYRICS:{unique_ptr<Lines> a((Lines*)l);if(w==serial){fetching=false;lines=move(*a);if(settings)InvalidateRect(settings,nullptr,FALSE);redraw();}return 0;}
 case WM_DESTROY:exiting=true;if(watcher)UnhookWinEvent(watcher);SetEvent(signalEvent);if(!smoke)tray(NIM_DELETE);PostQuitMessage(0);return 0;
 }return DefWindowProcW(h,u,w,l);
}
#include "Tests.inl"
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR args,int){
 SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
 wchar_t path[32768];GetModuleFileNameW(nullptr,path,32768);dir=path;dir.resize(dir.find_last_of(L'\\')+1);ini=dir+L"Lyra.ini";
 GdiplusStartupInput gi;ULONG_PTR token=0;if(GdiplusStartup(&token,&gi,nullptr)!=Ok)return 5;
 mem=CreateCompatibleDC(nullptr);
 if(wcscmp(args,L"--test")==0){prefs::preview();return test();}
 if(wcscmp(args,L"--bench")==0){
   int rc=test();if(rc)return rc;
   scale=1.25f;cfg.mode=2;cfg.size=2;resizeBuffer(px(454),px(46));
   song.title=L"长歌名排版测试 · A Very Long Track Title / 现场录音特别版";song.artist=L"知音栏测试";song.album=L"测试专辑";
   cfg.lyrics=0;paint();
   CLSID png{0x557cf406,0x1a04,0x11d3,{0x9a,0x73,0,0,0xf8,0x1e,0xf3,0x2e}};
   {Bitmap sample(W,H,W*4,PixelFormat32bppPARGB,(BYTE*)pixels);sample.Save((dir+L"large.png").c_str(),&png,nullptr);}
   DWORD base=GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS);
   for(int i=0;i<600;i++){song.pos=350LL*i;paint();}
   if(GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS)>base+2)return 9;
   for(int i=0;i<12;i++){paint();Sleep(1000);}return 0;
 }
 auto single=CreateMutexW(nullptr,FALSE,L"Local\\LyraTaskbar_202612");
 if(wcscmp(args,L"--ui-check")&&(!single||GetLastError()==ERROR_ALREADY_EXISTS)){
   MessageBoxW(nullptr,L"知音栏正在运行。请先右键托盘图标退出旧版，再打开新版。",L"Lyra",MB_ICONINFORMATION);return 0;
 }
 cfg.read();source=get(L"Source13",L"@auto");if(source==L"@system")source.clear();
 order=parseOrder(get(L"Priority",L"012345"));useMeter=opt(L"LevelFallback",1,1)!=0;
 signalEvent=CreateEventW(nullptr,FALSE,FALSE,nullptr);
 WNDCLASSW wc{};wc.hInstance=instance;wc.lpfnWndProc=wnd;wc.hCursor=LoadCursorW(nullptr,IDC_HAND);wc.lpszClassName=L"LyraTaskPlayer";
 if(!RegisterClassW(&wc))return 6;
 bar=CreateWindowExW(WS_EX_LAYERED|WS_EX_TOOLWINDOW|WS_EX_TOPMOST|WS_EX_NOACTIVATE,wc.lpszClassName,L"知音栏 · Lyra",WS_POPUP,0,0,1,1,nullptr,nullptr,instance,nullptr);
 if(!bar)return 7;
 if(wcscmp(args,L"--ui-check")==0){
   smoke=true;if(int ret=regression())return ret;cfg=Settings{};cfg.online=0;
   song.title=L"Listen";song.artist=L"Artist";song.album=L"Album";song.play=true;song.stamp=GetTickCount64();
   for(float k:{1.f,1.25f,1.5f,2.f}){
     scale=k;
     for(int mode:{0,1,2}){
       cfg.mode=mode;resizeBuffer(px(preferredWidth()),px(46));
       if(!present())return 12;
       if(hit(px(65),H/2)!=4||hit(px(14),H/2)!=2)return 13;
       for(int id:{1,2,3})if(hit(centerOf(id),H/2)!=(mode?id:4))return 14;
       if(((DWORD*)pixels)[0]>>24)return 15;
       unsigned a=((DWORD*)pixels)[(H/2)*W+W/2]>>24;if(a<80||a>225)return 16;
     }
   }
   for(int speed:{1,2}){
    cfg.motion=speed;oldMode=0;animAt=GetTickCount64();animFrom=px(190);
    int last=0,target=px(446);
    while(animAt){int v=animatedWidth(target);if(v<last||v>target)return 17;last=v;resizeBuffer(v,H);if(!present())return 18;Sleep(14);}
    if(last!=target)return 19;
   }
   openSettings();if(!settings||!IsWindow(settings))return 20;
   for(int mode=0;mode<3;mode++){
    cfg.mode=mode;cfg.extra=22;auto original=preferredWidth();
    song.play=false;cfg.idle=1;inactivity.since=GetTickCount64()-3000;checkIdle();
    if(!idleMini||preferredWidth()!=136||idleHidden)return 66;
    song.play=true;checkIdle();if(idleMini||preferredWidth()!=original||cfg.mode!=mode)return 67;
    song.play=false;cfg.idle=0;inactivity.since=GetTickCount64()-3000;checkIdle();if(!idleHidden)return 68;
    song.play=true;checkIdle();if(idleHidden||cfg.mode!=mode||cfg.extra!=22)return 69;
   }
   for(int j=0;j<5;j++){prefs::action(10+j);if(prefs::page!=j||prefs::entries().size()!=6)return 21;
   InvalidateRect(settings,nullptr,TRUE);SendMessageW(settings,WM_PAINT,0,0);}
   prefs::action(10);prefs::adjust(1,465.f);if(cfg.opacity!=55)return 22;
   // Test the owner relationship with a private hidden window, never with Explorer.
   linkTaskbar(settings);
   if(GetWindow(bar,GW_OWNER)!=settings)return 75;
   SetWindowLongPtrW(bar,GWLP_HWNDPARENT,0);
   if(GetWindow(bar,GW_OWNER)!=nullptr)return 76;
   wchar_t tmp[MAX_PATH]{},file[MAX_PATH]{};
   if(!GetTempPathW(MAX_PATH,tmp)||!GetTempFileNameW(tmp,L"lyr",0,file))return 77;
   auto saved=ini;ini=file;
   prefs::action(14);prefs::action(109); // Bilibili to first position
   cfg.idle=0;cfg.mode=2;cfg.extra=32;cfg.save();
   Settings restored;restored.read();
   bool ok=restored.idle==0&&restored.mode==2&&restored.extra==32&&get(L"Source13")==L"@auto"&&get(L"Priority")==L"301245";
   ini=saved;DeleteFileW(file);if(!ok)return 78;
   DestroyWindow(settings);if(settings)return 23;return 0;
 }
 smoke=wcscmp(args,L"--smoke")==0;
 if(smoke){resizeBuffer(318,46);SetTimer(bar,5,10000,nullptr);}
 else{linkTaskbar();watcher=SetWinEventHook(EVENT_SYSTEM_FOREGROUND,EVENT_SYSTEM_FOREGROUND,nullptr,focusChanged,0,0,WINEVENT_OUTOFCONTEXT);
 resetMsg=RegisterWindowMessageW(L"TaskbarCreated");tray(NIM_ADD);refresh();SetTimer(bar,1,1800,nullptr);}
 thread(media).detach();
 MSG msg;while(GetMessageW(&msg,nullptr,0,0)>0){TranslateMessage(&msg);DispatchMessageW(&msg);}
 art.reset();if(bitmap){SelectObject(mem,oldBmp);DeleteObject(bitmap);}DeleteDC(mem);GdiplusShutdown(token);
 ExitProcess(0);
}


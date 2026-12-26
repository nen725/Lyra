// Priority is evaluated only among playing apps. An idle, paused player
// can still be retained for resume without blocking another active source.
using Order=array<int,6>;
constexpr Order defaults{0,1,2,3,4,5};
const wchar_t* groupName(int g){
 static const wchar_t* names[]={L"Apple Music",L"网易云音乐",L"抖音",L"哔哩哔哩",L"浏览器",L"其他应用"};
 return names[clamp(g,0,5)];
}
int groupOf(const wstring& id){
 auto s=low(id);
 if(apple(id)||s==L"@apple")return 0;
 for(auto v:{L"cloudmusic",L"neteasemusic",L"netease.music",L"网易云音乐"})if(s.find(v)!=wstring::npos)return 1;
 for(auto v:{L"douyin",L"抖音",L"bytedance.aweme"})if(s.find(v)!=wstring::npos)return 2;
 for(auto v:{L"bilibili",L"哔哩哔哩",L"pilipala"})if(s.find(v)!=wstring::npos)return 3;
 for(auto v:{L"msedge",L"microsoftedge",L"chrome",L"firefox",L"brave",L"vivaldi",L"opera",L"browser"})if(s.find(v)!=wstring::npos)return 4;
 return 5;
}
wstring serialize(const Order& o){wstring v;for(auto x:o)v+=wchar_t(L'0'+x);return v;}
Order parseOrder(wstring value){
 if(value.size()!=6)return defaults;auto sorted=value;sort(sorted.begin(),sorted.end());
 if(sorted!=L"012345")return defaults;Order o;for(int i=0;i<6;i++)o[i]=value[i]-L'0';return o;
}
struct Route{wstring id=L"@auto";Order order=defaults;bool meter=true;};
Order order=defaults;
bool useMeter=true;
Route routing(){lock_guard lk(guard);return {source,order,useMeter};}
struct Choice{
 int selected=-1,best=99999;
 void add(const Route&r,int idx,const wstring& id,bool play,bool current,bool same,bool basic=false){
   if(!r.id.empty()&&r.id!=L"@auto"&&r.id!=id&&
      !(groupOf(r.id)<4&&groupOf(id)==groupOf(r.id)))return;
   if(r.id.empty()&&!current)return;
   int group=groupOf(id);
   int rank=int(find(r.order.begin(),r.order.end(),group)-r.order.begin());
   int val=(play?0:1000)+rank*16+(basic?8:0)+(current?0:2)+(same?0:1);
   if(val<best){best=val;selected=idx;}
 }
};
// Fallback for three desktop players without SMTC. Only read the process
// basename and peak level on the default render endpoint. No sample capture.
struct LevelProbe{
 struct Match{wstring id;ULONGLONG heard=0;};
 array<Match,4> active{};
 ULONGLONG next=0;
 void scan(ULONGLONG now){
   next=now+1450;
   winrt::com_ptr<IMMDeviceEnumerator> dev;
   if(FAILED(CoCreateInstance(__uuidof(MMDeviceEnumerator),nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(dev.put()))))return;
   winrt::com_ptr<IMMDevice> speakers;
   if(FAILED(dev->GetDefaultAudioEndpoint(eRender,eMultimedia,speakers.put())))return;
   winrt::com_ptr<IAudioSessionManager2> mgr;
   if(FAILED(speakers->Activate(__uuidof(IAudioSessionManager2),CLSCTX_ALL,nullptr,mgr.put_void())))return;
   winrt::com_ptr<IAudioSessionEnumerator> list;
   if(FAILED(mgr->GetSessionEnumerator(list.put())))return;
   int count=0;list->GetCount(&count);
   for(int i=0;i<count;i++){
     winrt::com_ptr<IAudioSessionControl> c;
     if(FAILED(list->GetSession(i,c.put())))continue;
     AudioSessionState state{};if(FAILED(c->GetState(&state))||state!=AudioSessionStateActive)continue;
     auto ctl=c.try_as<IAudioSessionControl2>();auto meter=c.try_as<IAudioMeterInformation>();
     DWORD pid=0;float level=0;
     if(!ctl||!meter||FAILED(ctl->GetProcessId(&pid))||!pid||FAILED(meter->GetPeakValue(&level))||level<.00015f)continue;
     HANDLE proc=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid);if(!proc)continue;
     wchar_t path[1024];DWORD size=1024;BOOL ok=QueryFullProcessImageNameW(proc,0,path,&size);CloseHandle(proc);
     if(!ok)continue;
     wstring name=PathFindFileNameW(path);int group=groupOf(name);if(group>=1&&group<=3)active[group]={name,now};
   }
 }
};
auto rankingChanged=[](auto const&,auto const&)noexcept{notify(4);};



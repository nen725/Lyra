// Settings is a separate, short-lived Win32 window. It shares only the UI thread.
namespace prefs {
constexpr int CW=652,CH=534;
float zoom=1;int page=0,hot=-1,focus=-1;bool keyboard=false;
enum Code{Mode,Theme,Opacity,Radius,Accent,Motion,FontName,Size,Face,Buttons,Progress,Album,Source,Lyrics,Online,Folder,Reload,Idle,Side,Inset,Width,Frame,Weight,Meter,Ranking};
struct Entry{Code key;const wchar_t* label;const wchar_t* help;int* value;vector<wstring> options;};
vector<wstring> appIDs;
vector<Entry> entries(){
 vector<wstring> names;for(auto &id:appIDs) names.push_back(id==L"@apple"?L"仅 Apple Music":sourceName(id));
 switch(page){
 case 0:return {
 {Theme,L"配色",L"跟随任务栏，或单独选择明暗模式",&cfg.theme,{L"跟随系统",L"浅色",L"深色"}},
 {Opacity,L"背景不透明度",L"数值越低，越能透出底下的任务栏",&cfg.opacity,{}},
 {Radius,L"圆角",L"调整玻璃面板的弧度",&cfg.radius,{}},
 {Accent,L"强调色",L"用于播放进度和同步歌词",&cfg.accent,{L"莓红",L"海蓝",L"薄荷",L"紫罗兰",L"黑白"}},
 {Frame,L"玻璃描边",L"沿面板边缘增加一圈微光",&cfg.rim,{}},
 {Motion,L"展开与收起",L"只在切换模式时播放动画",&cfg.motion,{L"无动画",L"轻快  ·  245 ms",L"舒缓  ·  375 ms"}}};
 case 1:return {
 {FontName,L"字体",L"自动模式下，英文优先使用 Segoe UI",&cfg.font,{L"自动搭配",L"微软雅黑 UI",L"等线",L"Segoe UI"}},
 {Size,L"字号",L"标题与副标题一起调整，适应任务栏高度",&cfg.size,{L"标准",L"大",L"特大"}},
 {Weight,L"突出歌名",L"适当加重标题，让两行文字更易区分",&cfg.bold,{}},
 {Face,L"显示封面",L"单击封面可播放或暂停",&cfg.cover,{}},
 {Album,L"显示专辑",L"在歌手名称后显示专辑名",&cfg.album,{}},
 {Progress,L"播放进度条",L"根据播放器提供的时间轴更新",&cfg.progress,{L"关闭",L"底部细线",L"文字下方"}}};
 case 2:return {
 {Mode,L"显示模式",L"也可以单击任务栏上的文字切换",&cfg.mode,{L"迷你",L"常规",L"完整"}},
 {Buttons,L"播放控制",L"常规和完整模式下显示上一首、播放、下一首",&cfg.buttons,{}},
 {Side,L"对齐位置",L"以主屏幕任务栏为准",&cfg.align,{L"靠左",L"通知区域旁"}},
 {Inset,L"向内偏移",L"避开任务栏已有图标",&cfg.offset,{}},
 {Width,L"额外宽度",L"让较长的歌名显示得更完整",&cfg.extra,{}},
 {Idle,L"无播放时",L"暂停约 2 秒后生效，恢复播放会回到原布局",&cfg.idle,{L"隐藏任务栏组件",L"迷你 CD · 暂无播放",L"保留当前布局"}}};
 case 4:{
  vector<Entry> groups;
  for(int x:order)groups.push_back({Ranking,groupName(x),L"",nullptr,{}});
  return groups;}
 default:return {
 {Source,L"播放来源",L"可选当前正在向 Windows 提供信息的应用",nullptr,names},
 {Lyrics,L"文字内容",L"没有同步歌词时自动显示歌曲信息",&cfg.lyrics,{L"歌名与歌手",L"歌词与歌名",L"歌名与歌词"}},
 {Online,L"在线匹配歌词",L"优先使用本地歌词，缺失时查询 LRCLIB",&cfg.online,{}},
 {Folder,L"本地歌词",L"支持 UTF-8 编码的同步 LRC 文件",nullptr,{}},
 {Reload,L"重新匹配",fetching?L"正在获取歌词…":lines.empty()?L"当前未加载同步歌词":L"已载入同步歌词",nullptr,{}},
 {Meter,L"应用音量辅助识别",L"缺少媒体信息时检测指定客户端的声音活动",nullptr,{}}};
 }}
bool slider(Code k){return k==Opacity||k==Radius||k==Inset||k==Width;}
int limit(Code k){return k==Opacity?100:k==Radius?22:k==Width?140:1000;}
int minimum(Code k){return k==Opacity?10:0;}
int rowTop(int i){return 108+i*60;}
int target(float x,float y){
 if(y>=53&&y<95&&x>=23&&x<628)return 10+int((x-23)/121);
 if(y>=479&&y<=519){if(x>=517&&x<629)return 21;if(x>=22&&x<151)return 20;}
 if(x>=23&&x<=629&&y>=108&&y<468){
  int row=int((y-108)/60);
  if(page==4){
   if(y-rowTop(row)<9||y-rowTop(row)>47)return -1;
   if(x>=418&&x<480)return 100+row*3;
   if(x>=486&&x<544)return 101+row*3;
   if(x>=551&&x<610)return 102+row*3;
   return -1;
  }
  return row;
 }
 return -1;
}
void syncApps(){
 appIDs={L"@auto",L"@apple",L""};for(auto const& a:song.apps)if(!apple(a))appIDs.push_back(a);
 if(find(appIDs.begin(),appIDs.end(),source)==appIDs.end())appIDs.push_back(source);
}
void panel(Graphics&g,bool d){
 g.SetSmoothingMode(SmoothingModeAntiAlias);g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
 Color bg(d?0xff202124:0xfff3f5f8),card(d?0xff2d2e32:0xfffefefe),fg(d?0xfff5f6fa:0xff191c22);
 Color weak(d?0xffbfc1c9:0xff5d6370),border(d?0xff414348:0xffe0e4eb),accent(d?0xff7dcaff:0xff0067bf),accentInk(d?0xff10141c:0xffffffff);
 Color field(d?0xff393b40:0xfffafbfd),hov(d?0xff393c42:0xffedf4fb);
 g.Clear(bg);
 auto txt=[&](wstring v,float x,float y,float w,float h,float f,Color c,bool center=false){textAt(g,v,x,y,w,h,f,c,0,false,center);};
 auto box=[&](float x,float y,float w,float h,float r,Color fill,Color stroke){
 pill(g,{x,y,w,h},r,stroke);pill(g,{x+.85f,y+.85f,w-1.7f,h-1.7f},r-.85f,fill);};
 txt(L"知音栏设置",24,6,260,41,21,fg);txt(page==4?L"多个应用播放时，优先显示排在前面的应用":L"更改实时生效",page==4?337.f:495.f,11,page==4?304.f:151.f,34,12,weak,true);
 pill(g,{23,54,606,40},8,border);
 for(int i=0;i<5;i++){
 float x=25.f+121*i;
 if(i==page||hot==10+i)pill(g,{x,56,118,36},6,i==page?card:hov);
 txt(array<const wchar_t*,5>{L"外观",L"字体与信息",L"布局与操作",L"音源与歌词",L"优先顺序"}[i],x,56,118,36,14,fg,true);
 if(page==i)pill(g,{x+44,88,29,3},1.5f,accent);
 }
 auto rows=entries();
 for(int i=0;i<(int)rows.size();i++){
 auto &r=rows[i];float y=(float)rowTop(i);
 box(23,y,606,56,7,hot==i?hov:card,keyboard&&focus==i?accent:border);
 if(r.key==Ranking){
   int group=order[i];
   bool current=song.play&&groupOf(song.id)==group;
   pill(g,{38,y+13,30,30},15,i?border:accent);
   txt(to_wstring(i+1),38,y+13,30,30,14,i?fg:accentInk,true);
   txt(r.label,82,y+7,250,22,15,fg);
   const wchar_t* note=current?L"正在显示":group==4?L"包括网页版视频和音乐":group==5?L"其他支持 Windows 媒体控制的应用":i==0?L"最优先":L"";
   if(!*note)note=group==1?L"网易云音乐客户端":group==2?L"抖音客户端":group==3?L"哔哩哔哩客户端":L"Windows 客户端";
   txt(note,82,y+29,320,19,12,current?accent:weak);
   for(int j=0;j<3;j++){
    float x=420+65.f*j;bool can=j==2?i<5:i>0;
    box(x,y+13,58,30,5,can&&hot==100+i*3+j?hov:field,border);
    txt(j==0?L"置顶":j==1?L"上移":L"下移",x,y+13,58,30,13,can?fg:Color(d?0xff76787e:0xffacb0bb),true);
   }
   continue;
 }
 txt(r.label,40,y+6,340,23,14,fg);txt(r.help,40,y+28,337,20,12,weak);
 int value=r.key==Meter?int(useMeter):r.value?*r.value:0;
 if(slider(r.key)){
 int lo=minimum(r.key),hi=limit(r.key);float rate=clamp(float(value-lo)/(hi-lo),0.f,1.f);
 float x=390+150*rate;
 pill(g,{390,y+26,150,4},2,border);pill(g,{390,y+26,150*rate,4},2,accent);
 box(x-9,y+19,18,18,9,card,border);pill(g,{x-5,y+23,10,10},5,accent);
 txt(to_wstring(value)+(r.key==Opacity?L"%":L" px"),546,y+11,71,34,12,fg,true);
 }else if(!r.options.empty()||r.key==Folder||r.key==Reload){
 wstring val;
 if(r.key==Folder)val=L"打开歌词文件夹";else if(r.key==Reload)val=L"重新加载";
 else if(r.key==Source)val=source==L"@apple"?L"仅 Apple Music":sourceName(source);else val=r.options.at(value);
 box(409,y+12,200,32,5,field,border);
 txt(val,421,y+12,167,32,13,fg);
 if(!r.options.empty()){Pen pen(weak,1.3f);g.DrawLine(&pen,586.f,y+26,591.f,y+31);g.DrawLine(&pen,591.f,y+31,596.f,y+26);}
 }else{
 txt(value?L"开":L"关",520,y+13,30,30,13,weak,true);
 box(561,y+17,46,22,11,value?accent:field,value?accent:weak);
 pill(g,{value?586.f:567.f,y+21,14,14},7,value?accentInk:weak);
 }}
 if(page==4)txt(source==L"@auto"?L"已启用自动切换":L"移动应用即可启用自动切换",164,480,330,34,13,weak,true);
 box(23,480,125,34,5,hot==20?hov:card,border);txt(L"恢复本页默认",23,480,125,34,13,fg,true);
 pill(g,{520,480,109,34},5,accent);txt(L"完成",520,480,109,34,14,accentInk,true);
}
void apply(bool save=true){
 if(save)cfg.save();
 SetTimer(bar,1,song.play?(cfg.lyrics?400:1000):1800,nullptr);
 refresh();if(settings)InvalidateRect(settings,nullptr,FALSE);
}
void selectSource(wstring id){
 {lock_guard lk(guard);source=id;}put(L"Source13",id.empty()?L"@system":id);notify();
}
void adjust(int i,float x,int step=0){
 auto v=entries();if(i<0||i>=(int)v.size()||!slider(v[i].key))return;
 auto r=v[i];int lo=minimum(r.key),hi=limit(r.key);
 int n=step?*r.value+step:(int)lround(lo+(x-390)/150*(hi-lo));
 *r.value=clamp(n,lo,hi);apply(false);
}
void reorder(int from,int to){
 if(from<0||from>=6||to<0||to>=6||to==from)return;
 {lock_guard lock(guard);
  for(int n=from;n!=to;){int step=n<to?1:-1;swap(order[n],order[n+step]);n+=step;}
 }
 focus=to;put(L"Priority",serialize(order));selectSource(L"@auto");apply(false);
}
void action(int i){
 if(i<0)return;
 if(page==4&&i>=100&&i<118){int row=(i-100)/3,op=(i-100)%3;reorder(row,op==0?0:op==1?row-1:row+1);return;}
 if(i>=10&&i<15){page=i-10;focus=0;InvalidateRect(settings,nullptr,FALSE);return;}
 if(i==21){DestroyWindow(settings);return;}
 if(i==20){
 Settings def;
 if(page==0){cfg.theme=def.theme;cfg.opacity=def.opacity;cfg.radius=def.radius;cfg.accent=def.accent;cfg.rim=def.rim;cfg.motion=def.motion;}
 if(page==1){cfg.font=def.font;cfg.size=def.size;cfg.bold=def.bold;cfg.cover=def.cover;cfg.album=def.album;cfg.progress=def.progress;}
 if(page==2){animate();cfg.mode=def.mode;cfg.buttons=def.buttons;cfg.align=def.align;cfg.offset=0;cfg.extra=0;cfg.idle=1;hidden=false;}
 if(page==3){cfg.online=0;cfg.lyrics=0;requestLyrics();{lock_guard lock(guard);useMeter=true;}put(L"LevelFallback",L"1");selectSource(L"@auto");}
 if(page==4){{lock_guard lock(guard);order=defaults;}put(L"Priority",serialize(order));selectSource(L"@auto");}
 apply();return;}
 syncApps();auto rows=entries();if(i>=(int)rows.size())return;auto r=rows[i];
 focus=i;
 if(slider(r.key))return;
 if(!r.options.empty()){
 HMENU m=CreatePopupMenu();
 for(int j=0;j<(int)r.options.size();j++)item(m,j+1,r.options[j],r.key==Source?appIDs[j]==source:*r.value==j);
 POINT pt{(LONG)(409*zoom),(LONG)((rowTop(i)+42)*zoom)};ClientToScreen(settings,&pt);
 int sel=TrackPopupMenu(m,TPM_RETURNCMD|TPM_RIGHTBUTTON,pt.x,pt.y,0,settings,nullptr)-1;DestroyMenu(m);
 if(sel<0||sel>=(int)r.options.size())return;
 if(r.key==Source)selectSource(appIDs[sel]);else{if(r.key==Mode)animate();*r.value=sel;if(r.key==Lyrics)requestLyrics();}
 }else if(r.key==Meter){{lock_guard lock(guard);useMeter=!useMeter;}put(L"LevelFallback",useMeter?L"1":L"0");notify();
 }else if(r.key==Online){
 if(cfg.online)cfg.online=0;
 else if(MessageBoxW(settings,L"本地缺少同步歌词时，向 lrclib.net 发送歌名、歌手、专辑与时长来匹配歌词。允许吗？",L"在线歌词",MB_YESNO|MB_DEFBUTTON2|MB_ICONQUESTION)==IDYES){cfg.online=1;if(!cfg.lyrics)cfg.lyrics=2;}
 requestLyrics();
 }else if(r.key==Folder){
 auto path=dir+L"Lyrics";CreateDirectoryW(path.c_str(),nullptr);ShellExecuteW(settings,L"open",path.c_str(),nullptr,nullptr,SW_SHOWNORMAL);
 }else if(r.key==Reload)requestLyrics();
 else if(r.value)*r.value=!*r.value;
 apply();
}

int drag=-1,pressed=-1;
LRESULT CALLBACK event(HWND h,UINT msg,WPARAM w,LPARAM l){
 auto x=GET_X_LPARAM(l)/zoom,y=GET_Y_LPARAM(l)/zoom;
 switch(msg){
 case WM_ERASEBKGND:return 1;
 case WM_PAINT:{
 PAINTSTRUCT ps{};HDC dc=BeginPaint(h,&ps);RECT r;GetClientRect(h,&r);
 HDC back=CreateCompatibleDC(dc);HBITMAP b=CreateCompatibleBitmap(dc,r.right,r.bottom);auto old=SelectObject(back,b);
 {Graphics g(back);g.ScaleTransform(zoom,zoom);panel(g,dark);}
 BitBlt(dc,0,0,r.right,r.bottom,back,0,0,SRCCOPY);SelectObject(back,old);DeleteObject(b);DeleteDC(back);EndPaint(h,&ps);return 0;}
 case WM_MOUSEMOVE:{
 if(drag>=0){adjust(drag,x);return 0;}
 int i=target(x,y);if(i!=hot){hot=i;TRACKMOUSEEVENT e{sizeof(e),TME_LEAVE,h,0};TrackMouseEvent(&e);InvalidateRect(h,nullptr,FALSE);}return 0;}
 case WM_MOUSELEAVE:hot=-1;InvalidateRect(h,nullptr,FALSE);return 0;
 case WM_LBUTTONDOWN:{
 keyboard=false;pressed=target(x,y);SetCapture(h);auto a=entries();
 if(pressed>=0&&pressed<(int)a.size()&&slider(a[pressed].key)&&x>370){drag=pressed;adjust(drag,x);}return 0;}
 case WM_LBUTTONUP:{
 int saved=pressed;bool slide=drag>=0;drag=pressed=-1;ReleaseCapture();
 if(slide)cfg.save();else if(saved==target(x,y))action(saved);return 0;}
 case WM_CAPTURECHANGED:if(drag>=0)cfg.save();drag=pressed=-1;return 0;
 case WM_KEYDOWN:{
 keyboard=true;int n=6;
 if(w==VK_ESCAPE){DestroyWindow(h);return 0;}
 if(w==VK_TAB&&(GetKeyState(VK_CONTROL)&0x8000)){action(10+(page+1)%5);return 0;}
 if(w==VK_UP||w==VK_DOWN||w==VK_TAB)focus=(focus+n+((w==VK_UP||(w==VK_TAB&&(GetKeyState(VK_SHIFT)&0x8000)))?-1:1))%n;
 if(w==VK_RETURN||w==VK_SPACE)action(focus);
 if(page==4&&(w==VK_LEFT||w==VK_RIGHT)){reorder(focus,focus+(w==VK_LEFT?-1:1));return 0;}
 if(w==VK_LEFT||w==VK_RIGHT){adjust(focus,0,w==VK_LEFT?-1:1);cfg.save();}
 if(IsWindow(h))InvalidateRect(h,nullptr,FALSE);return 0;}
 case WM_DPICHANGED:{RECT* r=(RECT*)l;zoom=HIWORD(w)/96.f;SetWindowPos(h,nullptr,r->left,r->top,r->right-r->left,r->bottom-r->top,SWP_NOZORDER|SWP_NOACTIVATE);return 0;}
 case WM_DESTROY:settings=nullptr;hot=-1;drag=pressed=-1;return 0;
 }return DefWindowProcW(h,msg,w,l);
}
void preview(){
 syncApps();Bitmap sample(CW*3/2,CH*3/2,PixelFormat32bppRGB);Graphics g(&sample);g.ScaleTransform(1.5f,1.5f);
 CLSID png{0x557cf406,0x1a04,0x11d3,{0x9a,0x73,0,0,0xf8,0x1e,0xf3,0x2e}};
 for(page=0;page<5;page++){panel(g,page==3);g.Flush(FlushIntentionSync);sample.Save((dir+L"Settings"+to_wstring(page)+L".png").c_str(),&png,nullptr);}page=0;
}
}
void openSettings(){
 if(settings){ShowWindow(settings,SW_RESTORE);SetForegroundWindow(settings);return;}
 prefs::syncApps();prefs::keyboard=false;prefs::focus=0;
 auto inst=GetModuleHandleW(nullptr);
 WNDCLASSW wc{};wc.hInstance=inst;wc.lpszClassName=L"LyraPreferences";wc.lpfnWndProc=prefs::event;
 wc.hIcon=LoadIconW(inst,MAKEINTRESOURCEW(101));wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);RegisterClassW(&wc);
 auto dpi=GetDpiForWindow(bar);RECT work{};SystemParametersInfoW(SPI_GETWORKAREA,0,&work,0);
 prefs::zoom=min({dpi/96.f,(work.bottom-work.top-55.f)/prefs::CH,(work.right-work.left-30.f)/prefs::CW});
 RECT r{0,0,(LONG)round(prefs::CW*prefs::zoom),(LONG)round(prefs::CH*prefs::zoom)};
 DWORD style=WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX;
 AdjustWindowRectExForDpi(&r,style,FALSE,0,dpi);int w=r.right-r.left,h=r.bottom-r.top;
 settings=CreateWindowExW(0,wc.lpszClassName,L"Lyra  ·  知音栏",style,(work.right+work.left-w)/2,(work.bottom+work.top-h)/2,w,h,nullptr,nullptr,inst,nullptr);
 if(!settings)return;
 BOOL useDark=dark;DwmSetWindowAttribute(settings,DWMWA_USE_IMMERSIVE_DARK_MODE,&useDark,sizeof(useDark));
 if(!smoke){ShowWindow(settings,SW_SHOWNORMAL);SetForegroundWindow(settings);}
}



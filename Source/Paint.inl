// Painting: one reusable back buffer, no animation loop.
HDC mem=nullptr;HBITMAP bitmap=nullptr,oldBmp=nullptr;void* pixels;int W,H;float scale=1;
bool dark=false,hidden=false,smoke=false;int over=0;unique_ptr<Bitmap> art;
int px(float v){return (int)lround(v*scale);}
void resizeBuffer(int w,int h){
 if(bitmap){SelectObject(mem,oldBmp);DeleteObject(bitmap);}
 W=w;H=h;BITMAPINFO b{};b.bmiHeader.biSize=40;b.bmiHeader.biWidth=W;b.bmiHeader.biHeight=-H;b.bmiHeader.biPlanes=1;b.bmiHeader.biBitCount=32;
 bitmap=CreateDIBSection(mem,&b,DIB_RGB_COLORS,&pixels,nullptr,0);oldBmp=(HBITMAP)SelectObject(mem,bitmap);
}
void loadArt(){
 art.reset();if(!song.image||song.image->empty())return;
 if(auto stream=SHCreateMemStream(song.image->data(),(UINT)song.image->size())){
 {Bitmap raw(stream);auto w=raw.GetWidth(),h=raw.GetHeight();
 if(w&&h&&w<=5200&&h<=5200){art=make_unique<Bitmap>(88,88,PixelFormat32bppPARGB);Graphics g(art.get());g.SetInterpolationMode(InterpolationModeHighQualityBilinear);
 int d=min(w,h);if(g.DrawImage(&raw,Rect(0,0,88,88),(w-d)/2,(h-d)/2,d,d,UnitPixel)!=Ok)art.reset();}}
 stream->Release();}
}
void roundPath(GraphicsPath&p,RectF r,float radius){
 float d=min({radius*2,r.Width,r.Height});float x=r.X,y=r.Y,w=r.Width,h=r.Height;
 if(d<1){p.AddRectangle(r);return;}
 p.AddArc(x,y,d,d,180,90);p.AddArc(x+w-d,y,d,d,270,90);p.AddArc(x+w-d,y+h-d,d,d,0,90);p.AddArc(x,y+h-d,d,d,90,90);p.CloseFigure();
}
int px(int v){return px(float(v));}
// A premultiplied surface keeps text and artwork opaque on the transparent taskbar.
bool idleMini=false,idleHidden=false;
int preferredWidth(){if(idleMini)return 136;return (cfg.mode==0?190:cfg.mode==1?328:446)+cfg.extra;}
int buttons(){return !idleMini&&!song.basic&&cfg.mode!=0&&cfg.buttons;}
int gap(){return px(cfg.mode==2?33:29);}
int centerOf(int id){return W-px(21)-(3-id)*gap();}
int animFrom=0,oldMode=0;ULONGLONG animAt=0;
double phase=1,ease=1;
double smooth(double t){t=clamp(t,0.,1.);return t*t*(3-2*t);}
int duration(){return cfg.motion==1?245:375;}
void finishMotion(){animAt=0;phase=ease=1;if(bar)KillTimer(bar,2);}
void animate(){
 BOOL allowed=TRUE;SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION,0,&allowed,0);
 if(!cfg.motion||!allowed||!IsWindowVisible(bar)||!W){finishMotion();return;}
 oldMode=(animAt||!buttons())?0:cfg.mode;animFrom=W;animAt=GetTickCount64();phase=ease=0;
 if(!SetTimer(bar,2,12,nullptr))finishMotion();
}
int frameWidth(int target,double t){
 phase=clamp(t,0.,1.);
 // Keep each control cluster still while fading it. Width changes in between.
 double begin=oldMode&&cfg.buttons?.20:0.,end=buttons()?.72:1.;
 double f=clamp((phase-begin)/(end-begin),0.,1.);
 ease=f*f*f*(10+f*(-15+6*f));
 return (int)lround(animFrom+(target-animFrom)*ease);
}
int animatedWidth(int target){
 if(!animAt)return target;
 double t=(GetTickCount64()-animAt)/double(duration());
 if(!cfg.motion||t>=1||target==animFrom){finishMotion();return target;}
 return frameWidth(target,t);
}
struct Layout{
 float textEnd,alpha;int mode;
};
Layout composition(){
 if(!animAt)return {buttons()?centerOf(1)-gap()*.54f:W-11*scale,buttons()?1.f:0.f,cfg.mode};
 int target=px(preferredWidth());
 auto bound=[](int m,int width)->float{
   if(!cfg.buttons||!m)return width-11*scale;
   return width-px(21)-2.54f*px(m==2?33:29);
 };
 float a=bound(oldMode,animFrom),b=bound(cfg.mode,target);
 float end=(float)(a+(b-a)*ease);
 if(phase<.20&&oldMode&&cfg.buttons)return {a,float(1-smooth(phase/.20)),oldMode};
 if(phase>.72&&buttons())return {b,float(smooth((phase-.72)/.28)),cfg.mode};
 return {min(end,W-10*scale),0.f,0};
}
int hit(int x,int y){
 if(y<0||y>=H||x<0||x>=W)return 0;
 if(idleMini)return 5;
 if(cfg.cover&&x<H&&!song.basic)return 2;
 if(animAt)return 0;
 if(buttons()&&x>=centerOf(1)-gap()/2)return clamp(1+(x-centerOf(1)+gap()/2)/gap(),1,3);
 return 4;
}
void pill(Graphics& g,RectF r,float radius,Color color){
 if(r.Width<=0||r.Height<=0)return;
 GraphicsPath p;roundPath(p,r,radius);SolidBrush b(color);g.FillPath(&b,&p);
}
void textAt(Graphics&g,wstring s,float x,float y,float w,float h,float fs,Color ink,int font=0,bool strong=false,bool center=false,wstring fallback=L""){
 if(s.empty()||w<4)return;
 bool cjk=any_of(s.begin(),s.end(),[](wchar_t c){return c>=0x2e80;});
 const wchar_t* name=font==1?L"Microsoft YaHei UI":font==2?L"DengXian":font==3?L"Segoe UI":cjk?L"Microsoft YaHei UI":strong?L"Segoe UI Semibold":L"Segoe UI Variable Text";
 FontFamily ff(name);Font f(ff.IsAvailable()?&ff:FontFamily::GenericSansSerif(),fs,FontStyleRegular,UnitPixel);
 StringFormat fmt(StringFormat::GenericTypographic());fmt.SetFormatFlags(StringFormatFlagsNoWrap);
 fmt.SetTrimming(StringTrimmingEllipsisCharacter);fmt.SetLineAlignment(StringAlignmentCenter);
 if(center)fmt.SetAlignment(StringAlignmentCenter);
 if(!fallback.empty()){RectF bound;g.MeasureString(s.c_str(),(int)s.size(),&f,PointF(0,0),&fmt,&bound);if(bound.Width>w-1)s=move(fallback);}
 SolidBrush b(ink);g.DrawString(s.c_str(),(int)s.size(),&f,RectF(x,y,w,h),&fmt,&b);
 if(strong&&(cjk||font!=0)){
 SolidBrush touch(Color(92,ink.GetR(),ink.GetG(),ink.GetB()));
 g.DrawString(s.c_str(),(int)s.size(),&f,RectF(x+.36f*scale,y,w,h),&fmt,&touch);}
}
void glyph(Graphics&g,float x,float y,int id,Color ink,float k){
 SolidBrush b(ink);
 if(!animAt&&over==id){SolidBrush hover(Color(dark?0x22ffffff:0x18001432));g.FillEllipse(&hover,x-k*12,y-k*12,24*k,24*k);}
 if(id==2&&song.play){
 for(int i:{-1,1})pill(g,{x+(3.2f*i-1.9f)*k,y-6.6f*k,3.8f*k,13.2f*k},k*1.25f,ink);return;}
 float sign=id==1?-1.f:1.f;
 float left=id==2?-4.5f:-6.2f,right=id==2?6.8f:3.25f;
 auto X=[&](float a){return x+a*k*sign;};float r=6.4f*k;
 GraphicsPath t;t.AddBezier(X(left),y-r+k,X(left),y-r-k,X(left+1.f),y-r-k,X(left+2.f),y-r);
 t.AddLine(X(left+2),y-r,X(right),y-k);t.AddBezier(X(right),y-k,X(right+1.5f),y-k*.3f,X(right+1.5f),y+k*.3f,X(right),y+k);
 t.AddLine(X(right),y+k,X(left+2),y+r);t.AddBezier(X(left+2),y+r,X(left+1),y+r+k,X(left),y+r+k,X(left),y+r-k);
 t.CloseFigure();g.FillPath(&b,&t);
 if(id!=2)pill(g,{X(id==1?6.15f:3.55f),y-r,2.6f*k,2*r},k*1.15f,ink);
}
void idleDisc(Graphics& g,float edge,float side,float k,bool d){
 float cx=edge+side*.5f,cy=cx,r=side*.46f;
 GraphicsPath disc(FillModeAlternate);
 disc.AddEllipse(cx-r,cy-r,2*r,2*r);
 disc.AddEllipse(cx-.135f*r,cy-.135f*r,.27f*r,.27f*r);
 LinearGradientBrush b(PointF(edge,edge),PointF(edge+side,edge+side),Color(174,132,167,217),Color(130,198,150,232));
 Color cs[]={{152,125,155,208},{206,239,250,255},{161,147,195,224},{186,246,220,251},{165,156,180,214}};
 REAL stops[]={0,.26f,.51f,.78f,1};b.SetInterpolationColors(cs,stops,5);g.FillPath(&b,&disc);
 Pen border(Color(d?0x90effaff:0x6449658b),.86f*k);
 g.DrawEllipse(&border,cx-r,cy-r,r*2,r*2);
 for(float ring:{.15f,.32f,.88f}){float a=ring*r;Pen pen(Color(139,255,255,255),k*.75f);g.DrawEllipse(&pen,cx-a,cy-a,a*2,a*2);}
 for(float angle:{-50.f,130.f}){
  Pen glint(Color(153,255,255,255),k*1.6f);glint.SetLineCap(LineCapRound,LineCapRound,DashCapRound);
  g.DrawArc(&glint,cx-.71f*r,cy-.71f*r,1.42f*r,1.42f*r,angle,26.f);
 }
}

void paint(){
 Bitmap surface(W,H,W*4,PixelFormat32bppPARGB,(BYTE*)pixels);Graphics g(&surface);g.Clear(Color(0,0,0,0));
 g.SetSmoothingMode(SmoothingModeAntiAlias);g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
 float k=scale,w=(float)W,h=(float)H;
 Color ink(dark?0xfff9faff:0xff141923),muted(dark?0xffd7dbe2:0xff414956);
 Color accent((dark?array<ARGB,5>{0xffff8092,0xff78ceff,0xff70e2bf,0xffcdb2ff,0xfff6f7fc}:array<ARGB,5>{0xffda3251,0xff0069b5,0xff00785e,0xff7746c3,0xff293142})[cfg.accent]);
 auto alpha=cfg.opacity*255/100;float radius=min(h/2-1,cfg.radius*k);
 GraphicsPath outer;roundPath(outer,{.5f,.5f,w-1,h-1},radius);
 // The system taskbar itself supplies the blurred backdrop. Only tint the surface.
 auto top=dark?Color(min(255,alpha+14),47,51,61):Color(min(255,alpha+29),255,255,255);
 auto bottom=dark?Color(alpha,19,22,30):Color(alpha,237,243,251);
 LinearGradientBrush glass(PointF(0,0),PointF(0,h),top,bottom);g.FillPath(&glass,&outer);
 if(cfg.rim){Pen line(Color(dark?0x42ffffff:0x80ffffff),1.1f*k);g.DrawPath(&line,&outer);}
 float side=h-k*11,edge=(h-side)/2;
 if(idleMini){
  idleDisc(g,edge,side,k,dark);
  textAt(g,L"暂无播放",h+k,0,w-h-k*9,h,k*(13.f+cfg.size),muted,cfg.font,false,true);
  return;
 }
 if(cfg.cover){
 GraphicsPath clip;roundPath(clip,{edge,edge,side,side},min(side*.5f,radius));
 if(art){
   // Fill the actual rounded path. GDI+ SetClip alone produces a hard-edged crop.
   TextureBrush image(art.get(),WrapModeTileFlipXY);
   image.TranslateTransform(edge,edge);
   image.ScaleTransform(side/art->GetWidth(),side/art->GetHeight());
   g.SetInterpolationMode(InterpolationModeHighQualityBilinear);
   g.FillPath(&image,&clip);
 }
 else{LinearGradientBrush grad(PointF(edge,edge),PointF(edge+side,edge+side),Color(255,255,125,91),Color(255,212,18,82));g.FillPath(&grad,&clip);
 for(int i=0;i<5;i++){float ht=side*array<float,5>{.21f,.44f,.62f,.32f,.19f}[i];pill(g,{edge+side*(.186f+.137f*i),h*.5f-ht*.5f,side*.081f,ht},side*.04f,Color(255,255,255));}}
 }
 auto layout=composition();
 if(layout.alpha>0){
   Color key((BYTE)lround(255*layout.alpha),ink.GetR(),ink.GetG(),ink.GetB());
   for(int i=1;i<=3;i++)glyph(g,w-px(21)-(3-i)*px(layout.mode==2?33:29),h*.48f,i,key,k*(layout.mode==2?1.04f:.94f));
 }
 float x=cfg.cover?h+2*k:12*k,right=layout.textEnd;
 auto now=song.now();double p=song.dur>0?clamp(double(now)/song.dur,0.,1.):0;
 if(cfg.progress&&!song.basic){
 float start=cfg.cover?edge+1*k:12*k,len=w-start-11*k,th=k*(cfg.progress==1?1.7f:2.55f);
 if(cfg.cover&&cfg.progress==2){start=x;len=right-x;}
 float y=h-k*3.6f; if(cfg.progress==2)y-=k*.55f;
 pill(g,{start,y,len,th},th/2,Color(dark?0x38ffffff:0x30071b35));
 pill(g,{start,y,float(len*p),th},th/2,accent);}
 wstring a=song.title,b=song.artist;
 if(cfg.album&&!song.album.empty())b+=(b.empty()?L"":L"  ·  ")+song.album;
 auto lyric=lyricAt(now);bool has=!lyric.empty()&&cfg.lyrics;
 if(a.empty()&&song.play&&!song.id.empty()){a=groupName(groupOf(song.id));b=L"正在播放";} 
 if(a.empty()){a=song.error.empty()?(source==L"@apple"?L"等待 Apple Music":L"暂无播放"):L"知音栏";b=song.error.empty()?L"右键打开设置":song.error;}
 else if(has){if(cfg.lyrics==1){b=a+(song.artist.empty()?L"":L" · "+song.artist);a=lyric;}else b=lyric;}
 if(b.empty())b=apple(song.id)?L"Apple Music":song.id;
 float usable=h-(cfg.progress?3.f:0.f)*k;
 float title=min((13.5f+cfg.size*1.5f)*k,usable*.389f),sub=min((11.5f+cfg.size*1.25f)*k,usable*.34f);
 float row=usable*.536f;
 textAt(g,a,x,k*.8f,right-x,row,title,has&&cfg.lyrics==1?accent:ink,cfg.font,cfg.bold);
 textAt(g,b,x,row-k*1.3f,right-x,usable-row,sub,has&&cfg.lyrics==2?accent:muted,cfg.font,false,false,(!has&&(cfg.mode==0||(animAt&&oldMode==0))&&!song.title.empty())?song.artist:L"");
}
bool present(POINT* dst=nullptr){
 if(!bitmap)return false;
 paint();BLENDFUNCTION blend{AC_SRC_OVER,0,255,AC_SRC_ALPHA};POINT zero{};SIZE size{W,H};
 return !!UpdateLayeredWindow(bar,nullptr,dst,&size,mem,&zero,0,&blend,ULW_ALPHA);
}



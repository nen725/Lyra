// Offline visual regression and hit-testing. No media commands or network.
int routeTests(){
 if(groupOf(L"AppleInc.AppleMusicWin_123!App")!=0||groupOf(L"cloudmusic.exe")!=1||
    groupOf(L"Douyin.exe")!=2||groupOf(L"Bilibili.exe")!=3||groupOf(L"msedge.exe")!=4)return 51;
 Route r;
 auto run=[&](bool applePlaying,bool biliPlaying,bool neteasePlaying){
   Choice c;c.add(r,0,L"AppleMusic.exe",applePlaying,false,true);
   c.add(r,3,L"bilibili.exe",biliPlaying,true,false);
   c.add(r,1,L"cloudmusic.exe",neteasePlaying,false,false);
   return c.selected;};
 if(run(true,true,true)!=0||run(false,true,true)!=1||run(false,true,false)!=3)return 52;
 r.order=parseOrder(L"302145");if(run(true,true,true)!=3||run(true,false,true)!=0)return 53;
 if(serialize(r.order)!=L"302145"||parseOrder(L"333333")!=defaults)return 54;
 r.id=L"@apple";if(run(false,true,true)!=0)return 55;
 r.id.clear();if(run(true,true,false)!=3)return 56;
 Choice m; r.id=L"@auto";m.add(r,1,L"AppleMusic.exe",false,false,false);
 m.add(r,2,L"douyin.exe",true,false,false,true);if(m.selected!=2)return 57;
 IdleState e;
 if(e.decide(true,false,0,10)!=2||e.decide(false,false,1,60)!=2||
    e.decide(false,false,1,1859)!=2||e.decide(false,false,1,1860)!=1||
    e.decide(true,false,1,1861)!=2||e.since!=0)return 58;
 if(e.decide(false,false,0,1900)!=2||e.decide(false,false,0,4000)!=0||
    e.decide(true,false,0,4010)!=2||e.decide(false,false,2,9000)!=2)return 59;
 for(int mode=0;mode<3;mode++){
   cfg.mode=mode;cfg.extra=64;int prevWidth=preferredWidth();
   idleMini=true;if(preferredWidth()!=136||buttons())return 60;
   idleMini=false;if(prevWidth!=preferredWidth()||cfg.mode!=mode||cfg.extra!=64)return 61;
 }
 cfg=Settings{};int start=prefs::page;prefs::page=4;
 if(prefs::target(445,258)!=106||prefs::target(510,258)!=107||prefs::target(570,258)!=108)return 62;
 prefs::page=start;return 0;
}
int regression(){
 if(int result=routeTests())return result;
 Track t;ArtSync f;
 auto a=make_shared<Bytes>(10,1),b=make_shared<Bytes>(11,2),c=make_shared<Bytes>(12,3);
 t.title=L"1";t.album=L"A";f.change(t,1);f.consider(t,a,1);if(t.image!=a)return 31;
 // Stale artwork on manual next, followed by the correct artwork alone.
 t.title=L"2";t.album=L"B";f.change(t,100);f.consider(t,a,100);f.consider(t,a,270);if(t.image||!f.due)return 32;
 f.consider(t,b,330);if(t.image||!f.due)return 33;
 f.consider(t,b,470);if(t.image!=b)return 34;
 // Same album, then two rapid skips before the first image is confirmed.
 t.title=L"3";f.change(t,500);f.consider(t,b,500);f.consider(t,b,670);if(t.image!=b)return 35;
 t.title=L"4";t.album=L"A";f.change(t,710);f.consider(t,a,710);
 t.title=L"5";t.album=L"C";f.change(t,750);f.consider(t,c,760);if(t.image)return 36;
 f.consider(t,c,900);if(t.image!=c)return 37;
 f.consider(t,b,920);f.consider(t,c,1060);if(t.image!=c)return 38;
 Gate gate;HWND fake=(HWND)(uintptr_t)123;
 if(gate.update(fake,10)||gate.update(fake,320)||gate.update(nullptr,325))return 39;
 if(gate.update(fake,640)||!gate.update(fake,1060)||gate.update(nullptr,1100))return 40;
 for(float z:{1.f,1.25f,1.5f,2.f})for(int i:{0,1,2})for(int j:{0,1,2}){
   if(i==j)continue;
   scale=z;cfg.mode=oldMode=i;animFrom=px(preferredWidth());animAt=1;
   cfg.mode=j;int end=px(preferredWidth());int last=animFrom;
   for(int n=0;n<=100;n++){
     W=frameWidth(end,n*.01);auto layout=composition();
     if((end>animFrom&&W<last)||(end<animFrom&&W>last))return 41;
     if(layout.alpha>0){
       if(W!=animFrom&&W!=end)return 42;
       if(layout.textEnd>W-px(21)-2*px(layout.mode==2?33:29)-px(10))return 43;
     }
     last=W;
   }
   if(W!=end)return 44;
 }
 finishMotion();W=0;scale=1;cfg=Settings{};return 0;
}
void sampleArt(){
 art=make_unique<Bitmap>(88,88,PixelFormat32bppPARGB);Graphics g(art.get());
 g.SetSmoothingMode(SmoothingModeAntiAlias);
 LinearGradientBrush sky(Point(0,0),Point(10,84),Color(255,26,50,100),Color(255,250,139,108));
 g.FillRectangle(&sky,0,0,88,88);SolidBrush sun(Color(255,255,219,164));g.FillEllipse(&sun,31,21,32,32);
 SolidBrush ridge(Color(255,91,66,119));
 PointF a[]={{0,45},{18,38},{55,59},{88,36},{88,88},{0,88}};g.FillPolygon(&ridge,a,6);
 SolidBrush hill(Color(255,29,36,73));
 PointF b[]={{0,51},{26,63},{62,48},{88,54},{88,88},{0,88}};g.FillPolygon(&hill,b,6);
 Pen p(Color(255,249,193,144),2.f);
 for(int y=62;y<80;y+=4){int x=(y-62)/3;g.DrawLine(&p,31+x,y,58-x,y);}
}
int test(){
 if(int ret=regression())return ret;
 sampleArt();
 Bitmap sheet(956,394,PixelFormat32bppRGB);
 Graphics canvas(&sheet);LinearGradientBrush wallpaper(Point(0,0),Point(956,394),Color(255,192,215,244),Color(255,187,233,222));canvas.FillRectangle(&wallpaper,0,0,956,394);
 CLSID png{0x557cf406,0x1a04,0x11d3,{0x9a,0x73,0,0,0xf8,0x1e,0xf3,0x2e}};
 song.title=L"After Sunset";song.artist=L"Lin Yu";song.album=L"Evening Tide";song.dur=210000;song.pos=87500;song.play=true;song.stamp=GetTickCount64();
 lines=parse(L"[offset:100]\n[00:10.00][01:20.45]晚风吹过树梢\n[01:30.5]下一行");
 if(lines.size()!=3||lines[1].first!=80350||lyricAt(87500)!=L"晚风吹过树梢"||!apple(L"AppleInc.AppleMusicWin_xyz!App")||apple(L"msedge.exe"))return 2;
 for(int i=0;i<3;i++){
 cfg.mode=i;cfg.size=1;if(i==2)song.title=L"落日来信";cfg.lyrics=i==2?2:0;scale=2;dark=i==2;
 resizeBuffer(px(preferredWidth()),px(46));paint();
 for(int y:{12,78})for(int x:{12,78})if(((DWORD*)pixels)[y*W+x]>>24>=250)return 45;
 if(((DWORD*)pixels)[46*W+46]>>24!=255)return 46;
 if(hit(10,10)!=2||hit(px(90),10)!=4||(i>0&&(hit(centerOf(3),10)!=3||hit(centerOf(2),10)!=2||hit(centerOf(1),10)!=1)))return 3;
 Bitmap out(W,H,W*4,PixelFormat32bppPARGB,(BYTE*)pixels);
 GraphicsPath mask;roundPath(mask,RectF(32.f,float(31+120*i),float(W),float(H)),20.f);
 canvas.DrawImage(&out,32,31+i*120,W,H);canvas.ResetClip();
 if(out.Save((dir+L"preview"+to_wstring(i)+L".png").c_str(),&png,nullptr)!=Ok)return 4;
  }canvas.Flush(FlushIntentionSync);art.reset();
 {Bitmap idleSheet(680,148,PixelFormat32bppRGB);Graphics draw(&idleSheet);
 LinearGradientBrush frost(Point(0,0),Point(680,148),Color(255,194,219,246),Color(255,182,236,217));
 draw.FillRectangle(&frost,0,0,680,148);
 idleMini=true;
 for(int j=0;j<2;j++){dark=j!=0;resizeBuffer(px(preferredWidth()),px(46));paint();
 Bitmap frame(W,H,W*4,PixelFormat32bppPARGB,(BYTE*)pixels);
 draw.DrawImage(&frame,36+336*j,28,W,H);}
 draw.Flush(FlushIntentionSync);idleMini=false;
 if(idleSheet.Save((dir+L"Lyra-idle.png").c_str(),&png,nullptr)!=Ok)return 65;}
 return sheet.Save((dir+L"Lyra-preview.png").c_str(),&png,nullptr)==Ok?0:8;
}


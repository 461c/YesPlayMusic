#include "win.h"
static H window;
#include "audio.h"
#define CAP 512
#define PATHLEN 1024
#define WIDTH 840
#define HEIGHT 508
#define INK 0x37231D
#define BLUE 0xEB5A32
#define MUTED 0x917E73
#define WHITE 0xFFFFFF
static W paths[CAP][PATHLEN],files[65536],label[128];
static int count,indexNow,top,dpi=96,drag;
static H dc,fonts[4];
static int px(int n){return (n*dpi+48)/96;}
static int clamp(int n,int hi){return n<0?0:n>hi?hi:n;}
static void refresh(void){InvalidateRect(window,0,0);}
static Str nameOf(Str p){
 Str name=p;
 while(*p){if(*p=='\\'||*p=='/')name=p+1;p++;}
 return name;
}
static void selectTrack(int n){
 if(!count)return;
 indexNow=(n+count)%count;
 if(indexNow<top || indexNow>=top+6)top=clamp(indexNow-2,count>6?count-6:0);
 startAudio(paths[indexNow]);refresh();
}

static const W filter[]=L"音乐文件\0*.mp3;*.flac;*.wav;*.m4a;*.aac;*.wma;*.ogg\0所有文件\0*.*\0";
static void choose(void){
 Open o={0}; files[0]=0;
 o.size=sizeof o;o.owner=window;o.file=files;o.maxFile=65536;o.filter=filter;
 o.caption=L"打开音乐 · 可多选";o.flags=0x80000|0x200|0x1000|8|4;
 if(!GetOpenFileNameW(&o))return;
 int len=lstrlenW(files);W *p=files+len+1;
 int n=0;
 if(o.offset<=len){
   if(len<PATHLEN)lstrcpynW(paths[n++],files,PATHLEN);
 }else{
   while(*p && n<CAP){
     int k=lstrlenW(p);
     if(len+k+2<=PATHLEN){
       W *dest=paths[n++];lstrcpynW(dest,files,PATHLEN);
       dest[len]='\\';lstrcpynW(dest+len+1,p,PATHLEN-len-1);
     }
     p+=k+1;
   }
 }
 if(n){count=n;top=0;selectTrack(0);}
}
static void toggle(void){
 if(!count){choose();return;}
 if(!player || failed){selectTrack(indexNow);return;}
 if(playing)(*player)->pause(player);else (*player)->play(player);
}
static void fill(int x,int y,int w,int h,int radius,U color){
 H brush=CreateSolidBrush(color),old=SelectObject(dc,brush);
 if(radius<0)Ellipse(dc,px(x),px(y),px(x+w),px(y+h));
 else if(radius)RoundRect(dc,px(x),px(y),px(x+w),px(y+h),px(radius*2),px(radius*2));
 else{ Rect r={px(x),px(y),px(x+w),px(y+h)};FillRect(dc,&r,brush); }
 SelectObject(dc,old);DeleteObject(brush);
}
static void text(int x,int y,int w,int h,Str str,int font,U color,int center){
 Rect r={px(x),px(y),px(x+w),px(y+h)};
 SelectObject(dc,fonts[font]);SetTextColor(dc,color);
 DrawTextW(dc,str,-1,&r,0x8000|0x800|0x20|4|center);
}
static void triangle(int x,int y,int d,int size,U color){
 Point p[3]={{px(x-d*size/2),px(y-size)},{px(x-d*size/2),px(y+size)},{px(x+d*size),px(y)}};
 H b=CreateSolidBrush(color),o=SelectObject(dc,b);Polygon(dc,p,3);SelectObject(dc,o);DeleteObject(b);
}
static void clockText(int x,L ticks){
 int s=(int)(ticks/10000000);
 wsprintfW(label,L"%02d:%02d",s/60,s%60);text(x,421,46,24,label,0,MUTED,1);
}
static void paint(H target,int barOnly){
 int w=px(WIDTH),off=barOnly?px(394):0,h=px(HEIGHT)-off;
 dc=CreateCompatibleDC(target);H bmp=CreateCompatibleBitmap(target,w,h);
 H original=SelectObject(dc,bmp);SelectObject(dc,GetStockObject(8));SetBkMode(dc,1);
 SetViewportOrgEx(dc,0,-off,0);
 if(!barOnly){
 fill(0,0,WIDTH,HEIGHT,0,WHITE);
 fill(28,22,34,34,10,BLUE);
 for(int i=0;i<4;i++){
   int height=(int[]){9,20,14,7}[i];
   fill(36+i*5,39-height/2,3,height,2,WHITE);
 }
 text(73,18,174,40,L"YesPlayMusic",3,INK,0);
 fill(238,27,53,23,6,0xffefe6);text(238,27,53,23,L"NEXT",1,BLUE,1);
 fill(672,19,140,40,11,BLUE);text(672,19,140,40,L"＋  打开音乐",2,WHITE,1);
 fill(28,83,286,286,22,0xffe4cf);
 // A record sleeve drawn with GDI, no decoded background bitmaps.
 fill(50,105,242,242,-1,0x462719);
 for(int r=116;r>=55;r-=4){
   fill(171-r,226-r,2*r,2*r,-1,0x614335);
   fill(172-r,227-r,2*r-2,2*r-2,-1,0x47291c);
 }
 fill(119,174,104,104,-1,BLUE);fill(149,204,44,44,-1,0xffcf91);
 fill(165,220,12,12,-1,WHITE);
 text(346,79,190,32,L"播放队列",3,INK,0);
 wsprintfW(label,L"%d 首",count);text(736,82,70,28,label,1,MUTED,1);
 if(!count){
   text(347,191,457,36,L"将音乐拖到这里",3,INK,1);
   text(347,234,457,26,L"或按 Ctrl + O 选择本地文件，可多选",1,MUTED,1);
 }
 for(int i=0;i<6 && top+i<count;i++){
   int n=top+i,y=120+42*i,on=n==indexNow;
   if(on)fill(343,y,469,40,10,0xfff2eb);
   wsprintfW(label,L"%02d",n+1);
   text(346,y,48,40,label,1,on?BLUE:MUTED,1);
   text(400,y,394,40,nameOf(paths[n]),on?2:1,on?BLUE:INK,0);
 }
 }
 fill(0,394,WIDTH,114,0,0xfaf8f7);
 text(29,412,234,32,count?nameOf(paths[indexNow]):L"暂未播放",2,INK,0);
 text(29,444,244,28,failed?L"无法播放，请检查文件或系统解码器":playing?L"正在播放 · 本地音乐":count?L"已暂停":L"本地音乐",0,failed?0x3444c4:MUTED,0);
 triangle(353,434,-1,9,INK);fill(342,425,3,18,1,INK);
 triangle(487,434,1,9,INK);fill(496,425,3,18,1,INK);
 fill(395,409,50,50,-1,BLUE);
 if(playing){fill(412,424,5,20,2,WHITE);fill(423,424,5,20,2,WHITE);}
 else triangle(419,434,1,11,WHITE);
 clockText(278,elapsed);clockText(517,duration);
 fill(280,476,280,4,2,0xe7dfda);
 int progress=duration>0?clamp((int)(elapsed*280/duration),280):0;
 if(progress)fill(280,476,progress,4,2,BLUE);
 fill(275+progress,473,10,10,-1,BLUE);
 wsprintfW(label,L"音量  %d",volume);text(615,428,73,28,label,1,MUTED,1);
 fill(695,440,110,4,2,0xe7dfda);int vx=volume*110/100;
 if(vx)fill(695,440,vx,4,2,BLUE);
 fill(690+vx,437,10,10,-1,BLUE);
 SetViewportOrgEx(dc,0,0,0);
 BitBlt(target,0,off,w,h,dc,0,0,0xcc0020);
 SelectObject(dc,original);DeleteObject(bmp);DeleteDC(dc);
}
static void slide(int x){
 if(drag==1)seek(duration*clamp(x-280,280)/280);
 if(drag==2)setVolume(clamp(x-695,110)*100/110);
 refresh();
}
static L proc(H h,U msg,Q w,L l){
 int x=(short)l*96/dpi,y=(short)(l>>16)*96/dpi;
 switch(msg){
 case 2: closeAudio();PostQuitMessage(0);return 0;
 case 15:{Paint ps;H target=BeginPaint(h,&ps);paint(target,ps.area.y>=px(394));EndPaint(h,&ps);return 0;}
 case 20:return 1;
 case 0x100:
   if(l&(1LL<<30) && (w==32||w=='O'))return 0;
   if(w==32)toggle();
   else if(w=='O')choose();
   else if(w==37||w==39)seek(elapsed+(w==37?-50000000:50000000));
   else if(w==38||w==40)setVolume(volume+(w==38?5:-5));
   else if(w==33||w==34)selectTrack(indexNow+(w==33?-1:1));
   refresh();return 0;
 case 0x113:
   if(player && !failed){poll();Rect bar={0,px(394),px(WIDTH),px(HEIGHT)};InvalidateRect(h,&bar,0);}
   return 0;
 case 0x201:
   if(x>=672 && x<=812 && y>=19 && y<=59)choose();
   else if(!count && x>=345 && y>120 && y<370)choose();
   else if(x>=343 && x<=812 && y>=120 && y<372 && top+(y-120)/42<count)selectTrack(top+(y-120)/42);
   else if(y>=466 && y<=493 && x>=270 && x<=570)drag=1;
   else if(y>=425 && y<=460 && x>=685 && x<=815)drag=2;
   else if(y>=407 && y<=460 && x>=329 && x<=511){
     if(x<382)selectTrack(indexNow-1);
     else if(x>458)selectTrack(indexNow+1);
     else toggle();
   }
   if(drag){SetCapture(h);slide(x);}return 0;
 case 0x200:if(drag)slide(x);return 0;
 case 0x202:if(drag){slide(x);drag=0;ReleaseCapture();}return 0;
 case 0x215:drag=0;return 0;
 case 0x20A:
   if(count>6){top=clamp(top+((short)(w>>16)>0?-1:1),count-6);refresh();}
   return 0;
 case 0x233:{
   H drop=(H)w;U n=DragQueryFileW(drop,~0u,0,0);int k=0;
   for(U i=0;i<n && k<CAP;i++)
     if(DragQueryFileW(drop,i,0,0)<PATHLEN && DragQueryFileW(drop,i,paths[k],PATHLEN))k++;
   DragFinish(drop);if(k){count=k;top=0;selectTrack(0);}return 0;
 }
 case 0x8001:
   if(w==generation){
     if(l)selectTrack(indexNow+1);
     else {closeAudio();failed=1;refresh();}
   }
   return 0;
 }
 return DefWindowProcW(h,msg,w,l);
}
static void error(Str msg){MessageBoxW(0,msg,L"YesPlayMusic Next",16);ExitProcess(1);}
void start(void){
 SetProcessDPIAware();
 if(CoInitializeEx(0,2)<0)error(L"无法初始化 COM。");
 H lib=LoadLibraryExW(L"mfplay.dll",0,0x800);
 if(lib)createPlayer=(CreatePlayer)GetProcAddress(lib,"MFPCreateMediaPlayer");
 if(!createPlayer)error(L"请先安装 Windows 媒体功能包（Media Feature Pack）。");
 H screen=GetDC(0);dpi=GetDeviceCaps(screen,88);ReleaseDC(0,screen);
 for(int i=0;i<4;i++){
   int sz=(int[]){12,14,16,22}[i];
   fonts[i]=CreateFontW(-px(sz),0,0,0,i<2?400:700,0,0,0,1,0,0,5,0,L"Microsoft YaHei UI");
 }
 H inst=GetModuleHandleW(0);
 Class cls={0,proc,0,0,inst,LoadIconW(0,(Str)32512),LoadCursorW(0,(Str)32512),0,0,L"YesPlayMusicNext"};
 if(!RegisterClassW(&cls))error(L"窗口初始化失败。");
 U style=0xca0000;Rect box={0,0,px(WIDTH),px(HEIGHT)};AdjustWindowRect(&box,style,0);
 window=CreateWindowExW(0,cls.name,L"YesPlayMusic Next  ·  本地音乐",style,0x80000000,0,box.r-box.x,box.b-box.y,0,0,inst,0);
 if(!window)error(L"无法打开播放器窗口。");
 DragAcceptFiles(window,1);SetTimer(window,1,350,0);ShowWindow(window,1);
 Msg m;
 while(GetMessageW(&m,0,0,0)>0){TranslateMessage(&m);DispatchMessageW(&m);}
 for(int i=0;i<4;i++)DeleteObject(fonts[i]);
 CoUninitialize();ExitProcess(0);
}

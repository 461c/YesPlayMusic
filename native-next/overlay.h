static void showMain(void);
static int overlayLine=-2;
static U overlayRev;
static int overlayPlaying=-1;
static L overlayProc(H h,U msg,Q w,L l){
 if(msg==20)return 1;
 if(msg==2){overlay=0;desktopLyrics=mini=0;return 0;}
 if(msg==0x205){DestroyWindow(h);return 0;}
 if(msg==0x201){
  int x=(short)l*96/dpi;
  if(x>474){DestroyWindow(h);return 0;}
  if(mini&&x>324){
   if(x<373)advance(-1,0);else if(x<426)toggle();else advance(1,0);
   InvalidateRect(h,0,0);return 0;
  }
  if(x<55){showMain();return 0;}
  ReleaseCapture();SendMessageW(h,0xa1,2,0);return 0;
 }
 if(msg==15){
  Paint ps;H target=BeginPaint(h,&ps);
  H oldDC=dc;dc=CreateCompatibleDC(target);
  H bmp=CreateCompatibleBitmap(target,px(520),px(82)),old=SelectObject(dc,bmp);
  SelectObject(dc,GetStockObject(8));SetBkMode(dc,1);
  fill(0,0,520,82,0,bg);logo(13,25);
  Str title=active()?now()->title:L"YesPlayMusic Next";
  Str lyric=currentLine>=0&&currentLine<lineCount?lines[currentLine].text:title;
  if(mini){
   text(60,10,258,32,title,3,ink,0);text(60,43,258,26,active()?now()->artist:L"本地音乐",1,mutedText,0);
   triangle(348,41,-1,8,ink);fill(337,33,3,16,1,ink);
   fill(380,20,42,42,-1,BLUE);
   if(playing){fill(394,33,5,16,2,WHITE);fill(403,33,5,16,2,WHITE);}else triangle(400,41,1,9,WHITE);
   triangle(452,41,1,8,ink);fill(461,33,3,16,1,ink);
  }else{
   text(55,8,416,36,lyric,4,accent,1);
   int next=currentLine+1;
   text(55,45,416,26,next>=0&&next<lineCount?lines[next].text:title,1,mutedText,1);
  }
  text(476,23,38,36,L"×",3,mutedText,1);
  if(duration)fill(0,79,clamp((int)(elapsed*520/duration),520),3,0,accent);
  BitBlt(target,0,0,px(520),px(82),dc,0,0,0xcc0020);
  SelectObject(dc,old);DeleteObject(bmp);DeleteDC(dc);dc=oldDC;EndPaint(h,&ps);return 0;
 }
 return DefWindowProcW(h,msg,w,l);
}
static void floating(int small){
 if(overlay&&mini==small){DestroyWindow(overlay);return;}
 mini=small;desktopLyrics=!small;
 if(!overlay){
  Class c={0,overlayProc,0,0,instance,0,arrow,0,0,L"YPMFloatingNext"};
  RegisterClassW(&c);
  overlay=CreateWindowExW(0x88,c.name,L"YesPlayMusic",(U)0x80000000,(GetSystemMetrics(0)-px(520))/2,
   GetSystemMetrics(1)-px(180),px(520),px(82),0,0,instance,0);
 }
 if(overlay){ShowWindow(overlay,4);InvalidateRect(overlay,0,0);}
}
static void overlayTick(void){
 if(!overlay)return;
 if(overlayLine!=currentLine||playRev!=overlayRev||overlayPlaying!=playing){
  overlayLine=currentLine;overlayRev=playRev;overlayPlaying=playing;InvalidateRect(overlay,0,0);
 }
}
static void bindKeys(int enable){
 for(int i=0;i<3;i++)UnregisterHotKey(window,70+i);
 hotkeys=0;
 if(enable){
  if(RegisterHotKey(window,70,0x4003,32)&&RegisterHotKey(window,71,0x4003,37)&&RegisterHotKey(window,72,0x4003,39))hotkeys=1;
  else{for(int i=0;i<3;i++)UnregisterHotKey(window,70+i);toast(L"全局快捷键已被其他程序占用");}
 }
 setPref(L"hotkeys",hotkeys);
}

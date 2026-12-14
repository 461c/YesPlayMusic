// A separate MFPlay video host keeps the audio queue intact while watching an MV.
static H videoWindow;
static Player video;
static int resumeMusic;
static U mvRev;
static void videoPage(Str id){
 if(!digits(id)||len(id)>22)return;
 W url[120];wsprintfW(url,L"https://music.163.com/#/mv?id=%s",id);
 ShellExecuteW(window,L"open",url,0,0,1);
}
static W videoId[24];
static L videoProc(H h,U msg,Q w,L l){
 switch(msg){
 case 2:{
  Player old=video;video=0;videoWindow=0;
  if(old){(*old)->shutdown(old);(*old)->release(old);}
  if(resumeMusic&&player&&!playing)(*player)->play(player);
  resumeMusic=0;return 0;
 }
 case 0x100:
  if(w==27){DestroyWindow(h);return 0;}
  if(w==37||w==39){
   Value pos={0},dur={0};
   if(video&&!(*video)->position(video,&timeFormat,&pos)&&!(*video)->duration(video,&timeFormat,&dur)){
    pos.ticks+=w==37?-50000000:50000000;
    if(pos.ticks<0)pos.ticks=0;
    if(pos.ticks<dur.ticks)(*video)->seek(video,&timeFormat,&pos);
   }
   return 0;
  }
  if(w!=32)break;
  // fall through
 case 0x201:
  if(video){
   int state=0;(*video)->state(video,&state);
   if(state==2)(*video)->pause(video);else (*video)->play(video);
  }
  return 0;
 case 5:if(video)(*video)->updateVideo(video);return 0;
 case 15:{
  Paint ps;H d=BeginPaint(h,&ps);
  if(video)(*video)->updateVideo(video);
  else FillRect(d,&ps.area,GetStockObject(4));
  EndPaint(h,&ps);return 0;
 }
 case 0x8010:
  if((Player)w==video){
   DestroyWindow(h);
   if(l)videoPage(videoId);
  }
  return 0;
 }
 return DefWindowProcW(h,msg,w,l);
}
static void videoEvent(H self,Event *e){
 if(videoWindow&&e&&video&&e->source==video&&(e->type==11||e->type==10||e->hr<0))
  PostMessageW(videoWindow,0x8010,(Q)video,e->type!=11);
}
static Sink videoCallbacks={query,retain,release,videoEvent};
static Sink *videoSink=&videoCallbacks;
static void playVideo(Str id,Str url){
 if(videoWindow)DestroyWindow(videoWindow);
 put(videoId,id);
 if(!*url){videoPage(id);return;}
 Class c={0,videoProc,0,0,instance,0,LoadCursorW(0,(Str)32512),GetStockObject(4),0,L"YPMNextVideo"};
 RegisterClassW(&c);
 int w=min(GetSystemMetrics(0)-40,1080),h=w*9/16+45;
 videoWindow=CreateWindowExW(0,c.name,L"YesPlayMusic · MV     空格暂停   ← → 跳转   Esc 关闭",0xcf0000,
  (GetSystemMetrics(0)-w)/2,max(0,(GetSystemMetrics(1)-h)/2),w,h,0,0,instance,0);
 if(!videoWindow){videoPage(id);return;}
 resumeMusic=playing;
 if(resumeMusic&&player)(*player)->pause(player);
 ShowWindow(videoWindow,1);
 if(createPlayer(url,1,0,&videoSink,videoWindow,&video)<0||!video){
  DestroyWindow(videoWindow);videoPage(id);return;
 }
 (*video)->volume(video,(float)volume/100.0f);
}

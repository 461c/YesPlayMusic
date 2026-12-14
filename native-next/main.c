#include "win.h"
static H window;
#include "audio.h"
#include "common.h"
#include "net.h"
#include "library.h"
#include "art.h"
#include "metadata.h"
#include "video.h"
#include "pins.h"
#include "controller.h"
#include "ui.h"

#include "portable.h"
#include "overlay.h"
#include "commands.h"

static Tray tray;
static H appIcon;
static int trayActive,hidden;
static void restore(void){
 hidden=0;ShowWindow(window,9);SetForegroundWindow(window);refresh();
 if(trayActive){Shell_NotifyIconW(2,&tray);trayActive=0;}
}
static void showMain(void){restore();}
static void hide(void){
 tray.size=sizeof tray;tray.hwnd=window;tray.id=1;tray.flags=7;tray.msg=0x8003;tray.icon=appIcon;
 put(tray.tip,L"YesPlayMusic Next");
 if(!trayActive)trayActive=Shell_NotifyIconW(0,&tray);
 if(!trayActive){toast(L"无法创建托盘图标");return;}
 hidden=1;ShowWindow(window,0);saveState();
}
static void trayMenu(void){
 Point p;GetCursorPos(&p);H menu=CreatePopupMenu();
 AppendMenuW(menu,0,A_RESTORE,L"显示播放器");
 AppendMenuW(menu,0,A_PREV,L"上一首");AppendMenuW(menu,0,A_TOGGLE,playing?L"暂停":L"播放");
 AppendMenuW(menu,0,A_NEXT,L"下一首");AppendMenuW(menu,0,AC_MINI,L"浮动播放器");AppendMenuW(menu,0,AC_LYRICS,L"桌面歌词");AppendMenuW(menu,0,A_QUIT,L"退出");
 SetForegroundWindow(window);int cmd=TrackPopupMenu(menu,0x102,p.x,p.y,0,window,0);
 DestroyMenu(menu);PostMessageW(window,0,0,0);
 if(cmd==A_RESTORE)restore();else if(cmd==A_PREV)advance(-1,0);
 else if(cmd==A_NEXT)advance(1,0);else if(cmd==A_TOGGLE){if(!active())restore();toggle();}
 else if(cmd==AC_MINI||cmd==AC_LYRICS)floating(cmd==AC_MINI);
 else if(cmd==A_QUIT)DestroyWindow(window);
}
static void editQueue(int row){
 if(row<0||row>=viewCount)return;
 if(isCards()){openItem(row);return;}
 Point p;GetCursorPos(&p);H menu=CreatePopupMenu();
 AppendMenuW(menu,0,1,L"立即播放");
 AppendMenuW(menu,0,2,L"下一首播放");
 AppendMenuW(menu,0,3,L"添加到队列末尾");
 int index=rowIndex(row);
 AppendMenuW(menu,0,4,index>=0&&lib[index].liked?L"取消喜欢":L"添加到我喜欢");
 if(view==QUEUE&&row!=st.qindex)AppendMenuW(menu,0,5,L"从队列移除");
 Song *song=rowSong(row);
 if(*song->id){
  AppendMenuW(menu,0,6,L"离线保存");
  if(cached(song->id))AppendMenuW(menu,0,7,L"移除此歌曲的离线音频");
  AppendMenuW(menu,0,8,L"加入云端歌单…");AppendMenuW(menu,0,9,L"云端喜欢");
  AppendMenuW(menu,0,10,L"取消云端喜欢");
  if(view==RESULTS&&resultKind==LIST)AppendMenuW(menu,0,11,L"从此云端歌单移除");
  AppendMenuW(menu,0,12,L"打开网易云歌曲页");
  if(fmPlaying)AppendMenuW(menu,0,16,L"私人 FM 不再推荐");
 }
 if(*song->artist)AppendMenuW(menu,0,13,L"搜索歌手");
 if(*song->album)AppendMenuW(menu,0,14,L"搜索专辑");
 AppendMenuW(menu,0,15,L"搜索相关 MV");
 int cmd=TrackPopupMenu(menu,0x102,p.x,p.y,0,window,0);DestroyMenu(menu);
 if(!cmd||row>=viewCount||isCards())return;
 if(cmd==1){playRow(row);return;}
 if(cmd>=6){
  if(cmd==6){if(view!=RESULTS||remember(song)>=0)saveOne(song->id);}
  if(cmd==7){
   W path[480];
   if(active()&&eq(now()->id,song->id)&&usingDisk){toast(L"请先切换到其他歌曲");return;}
   if(cachedFile(song->id,path,LEN(path))&&MessageBoxW(window,L"移除此歌曲的离线音频？曲库记录仍保留。",L"离线音乐",0x124)==6){
    if(DeleteFileW(path)){
     if(cachePath(song->id,path,LEN(path),L".lrc"))DeleteFileW(path);
     if(cachePath(song->id,path,LEN(path),L".tlrc"))DeleteFileW(path);
     rebuild();toast(L"已移除离线音频");
    }else toast(L"无法移除当前音频");
   }
  }
  if(cmd==8&&requireUser()){put(pickTrack,song->id);page(BY_USER,userId);picking=1;}
  if(cmd==9||cmd==10)mutate(cmd==9?LIKE:UNLIKE,song->id,L"",cmd==9?L"添加到网易云我喜欢的音乐？":L"从网易云我喜欢的音乐移除？");
  if(cmd==11)mutate(REMOVE_TRACK,song->id,resultQuery,L"从此云端歌单移除所选歌曲？");
  if(cmd==12){wsprintfW(label,L"https://music.163.com/#/song?id=%s",song->id);ShellExecuteW(window,L"open",label,0,0,1);}
  if(cmd==13)page(FIND_ARTISTS,song->artist);
  if(cmd==14)page(FIND_ALBUMS,song->album);
  if(cmd==15)page(FIND_VIDEOS,song->title);
  if(cmd==16)mutate(FM_SKIP,song->id,L"",L"标记该 FM 歌曲为不再推荐？");
  return;
 }
 if(cmd==5 && view==QUEUE && row!=st.qindex){
  for(int i=row;i<st.qlen-1;i++)queue[i]=queue[i+1];
  if(st.qindex>row)st.qindex--;
  st.qlen--;dirty=1;rebuild();refresh();return;
 }
 index=view==RESULTS?remember(&results[row]):rowIndex(row);
 if(index<0){toast(L"曲库已满");return;}
 if(cmd==4){like(index);return;}
 if(st.qlen==MAX_QUEUE){toast(L"队列已满");return;}
 int at=cmd==2&&st.qlen?st.qindex+1:st.qlen;
 for(int i=st.qlen;i>at;i--)queue[i]=queue[i-1];
 queue[at]=index;st.qlen++;dirty=1;rebuild();
 if(!active()){st.qindex=0;prepare(queue[0],1,0);}
 toast(cmd==2?L"已添加到下一首":L"已加入播放队列");
}
static void memory(void){
 struct { U cb,faults; Q peak,working,peakPaged,paged,peakNon,non,page,peakPage,privateBytes; } m={0};
 m.cb=sizeof m;
 if(K32GetProcessMemoryInfo(GetCurrentProcess(),&m,m.cb)){
  wsprintfW(label,L"当前工作集   %d MiB\n峰值工作集   %d MiB\n专用提交量   %d MiB\n\n曲库   %d 首     队列   %d 首\n以上为原生播放器进程。",(int)(m.working>>20),(int)(m.peak>>20),(int)(m.privateBytes>>20),st.count,st.qlen);
#ifdef WITH_RUNTIME
  if(managed){
   W extra[120];int app=(int)(m.working>>20);
   if(livePort()&&K32GetProcessMemoryInfo(apiChild,&m,m.cb)){
    int child=(int)(m.working>>20);
    wsprintfW(extra,L"\n内置 API 工作集   %d MiB     两进程相加   %d MiB",child,app+child);
    cat(label,extra);
   }else{cat(label,L"\n");cat(label,apiStatus());}
  }
#endif
  MessageBoxW(window,label,L"YesPlayMusic Next  ·  内存快照",64);
 }
}
static void cleanMissing(void){
 if(MessageBoxW(window,L"移除系统确认不存在的本地曲目？请先连接存有音乐的移动硬盘。不会删除磁盘文件。",L"整理音乐库",0x24)!=6)return;
 static int map[MAX_LIB];int k=0,n=st.count;
 for(int i=0;i<n;i++){
  if(!isOnline(i)&&i!=st.now&&GetFileAttributesW(lib[i].path)==~0u){
   U e=GetLastError();if(e==2||e==3){map[i]=-1;continue;}
  }
  if(k!=i)copy(&lib[k],&lib[i],sizeof(Track));
  map[i]=k++;
 }
 if(active())st.now=map[st.now];
 st.count=k;k=0;
 for(int i=0;i<st.qlen;i++)if(map[queue[i]]>=0){
  if(i==st.qindex)st.qindex=k;
  queue[k++]=map[queue[i]];
 }
 st.qlen=k;st.qindex=clamp(st.qindex,max(0,k-1));dirty=1;rebuild();
 wsprintfW(label,L"已移除 %d 个失效路径",n-st.count);toast(label);
}
static void changeVolume(int v){muted=0;setVolume(v);dirty=1;refresh();}
static void slide(int x){
 if(drag==1&&player)seek(duration*clamp(x-rangeX,rangeW)/rangeW);
 if(drag==2)changeVolume(clamp(x-volX,88)*100/88);
 refresh();
}
static void action(int id){
 if(!id)return;
 SetFocus(window);
 if(id>=AC_ACCOUNT&&id<=AC_WATCH){extraAction(id);refresh();return;}
 if(id>=A_LINE){
  int i=max(currentLine,0)+id-A_LINE-6;if(i>=0&&i<lineCount)seek((L)lines[i].ms*10000);
 }else if(id>=A_STAR){
  int n=top+id-A_STAR;
  if(n<viewCount)like(view==RESULTS?remember(&results[n]):rowIndex(n));
 }else if(id>=A_ROW)playRow(top+id-A_ROW);
 else if(id>=A_TOP&&id<A_TOP+5)search(LIST,chartIDs[id-A_TOP]);
 else if(id>=A_HOME&&id<=A_PREFS){
  if(id==A_LIB){*keyword=0;SetWindowTextW(windowEdit,L"");}
  if(id==A_WORDS&&view==WORDS)navigate(previousView);
  else navigate(id-A_HOME);
 }else switch(id){
 case A_CLEAR:SetWindowTextW(windowEdit,L"");*keyword=0;top=0;rebuild();SetFocus(windowEdit);break;
 case A_FIND:
  if(view==WORDS)navigate(previousView);
  SetFocus(windowEdit);SendMessageW(windowEdit,0xb1,0,-1);break;
 case A_LIBRARY_SEARCH:
  GetWindowTextW(windowEdit,keyword,LEN(keyword));navigate(LIBRARY);SetFocus(windowEdit);break;
 case A_PLAYALL:st.mode=LOOP;playRow(0);break;
 case A_SHUFFLE:if(viewCount){st.mode=RANDOM;seed=noise(seed+GetTickCount());playRow(seed%viewCount);}break;
 case A_FAV:if(active())like(st.now);else toast(L"先选择一首歌曲");break;
 case A_OPEN:choose();break;
 case A_FOLDER:folder();break;
 case A_BACK:navigate(previousView);break;
 case A_TOGGLE:toggle();break;
 case A_PREV:advance(-1,0);break;
 case A_NEXT:advance(1,0);break;
 case A_MODE:st.mode=(st.mode+1)%3;dirty=1;
  toast(st.mode==LOOP?L"列表循环":st.mode==ONE?L"单曲循环":L"随机播放");break;
 case A_MUTE:
  if(volume){lastVolume=volume;muted=1;setVolume(0);}else changeVolume(lastVolume);
  break;
 case A_THEME:st.dark=!st.dark;theme();dirty=1;InvalidateRect(windowEdit,0,1);break;
 case A_API:logoutUser(0);releaseJob(pending[0]);pending[0]=0;st.local=!st.local;dirty=1;searchRev++;searching=0;
#ifdef WITH_RUNTIME
  if(managed&&st.local){toast(apiStatus());break;}
#endif
  toast(st.local?L"已切换至本地 API，请确保服务已启动":L"已切换至网易云公开接口");break;
 case A_DIAG:memory();break;
 case A_TRAY:hide();break;
 case A_CLEAN:cleanMissing();break;
 case A_CLEARHISTORY:
  if(MessageBoxW(window,L"清空最近播放记录？不会删除歌曲。",L"最近播放",0x24)==6){
   for(int i=0;i<st.count;i++)lib[i].recent=0;
   st.lastPlayed=0;dirty=1;rebuild();
  }break;
 case A_SEEK:case A_VOLUME:drag=id==A_SEEK?1:2;SetCapture(window);slide(mx);break;
 }
 refresh();
}
static void tick(void){
 static int ticks;
#ifdef WITH_RUNTIME
 static int previous=-2;
 int currentPort=apiStarting()?-1:livePort();
 if(managed&&currentPort!=previous){previous=currentPort;refresh();}
#endif
 if(sleepMinutes&&(int)(GetTickCount()-sleepUntil)>=0){
  sleepMinutes=0;if(player)(*player)->pause(player);
  if(resolving){playRev++;resolving=0;}
  toast(L"定时暂停已生效");
 }
 if(view==ACCOUNT&&!authBusy&&qrNext&&(int)(GetTickCount()-qrNext)>=0)authRequest(QCHECK);
 overlayTick();
 for(int i=0;i<LEN(jobs);i++)if(jobs[i])delivered(i);
 if(++ticks==40){saveState();ticks=0;}
 if(*notice && (int)(GetTickCount()-noticeUntil)>=0){*notice=0;refresh();}
 if(!player||failed||!active())return;
 int was=playing;L old=elapsed;poll();
 if(pendingSeek && duration>0 && playing){
  if(pendingSeek<duration-20000000)seek(pendingSeek);
  pendingSeek=0;
 }
 if(duration>0 && !now()->seconds)now()->seconds=(int)(duration/10000000);
 if(old==elapsed&&was==playing)return;
 int line=lineAt(lines,lineCount,(int)(elapsed/10000));
 int all=(line!=currentLine&&view==WORDS)||(was!=playing&&view==HOME);currentLine=line;
 if(hidden || IsIconic(window))return;
 if(all)refresh();else{Rect r={0,px(bar),px(width),px(height)};InvalidateRect(window,&r,0);}
}
static void keys(Q w,L flags){
 int ctrl=GetKeyState(17)<0,shift=GetKeyState(16)<0;
 if((flags&(1LL<<30))&&w!=37&&w!=38&&w!=39&&w!=40)return;
 if(ctrl&&w=='B')floating(1);
 else if(ctrl&&w=='J')floating(0);
 else if(ctrl&&w=='I')navigate(ACCOUNT);
 else if(ctrl&&w=='O')action(shift?A_FOLDER:A_OPEN);
 else if(ctrl&&w=='F')action(A_FIND);
 else if(ctrl&&w=='M')action(shift?A_DIAG:A_TRAY);
 else if(ctrl&&w=='D')action(A_FAV);
 else if(ctrl&&w=='L')action(A_WORDS);
 else if(ctrl&&w=='T')action(A_THEME);
 else if(w==27)navigate(view==WORDS?previousView:HOME);
 else if(w==32)action(A_TOGGLE);
 else if(w==37||w==39)seek(elapsed+(w==37?-50000000:50000000));
 else if(w==38||w==40)changeVolume(volume+(w==38?5:-5));
 else if(w==33||w==34)advance(w==33?-1:1,0);
 refresh();
}
typedef struct {Point reserve,maxsize,maxpos,mintrack,maxtrack;} Limits;
static L proc(H h,U msg,Q w,L l){
 switch(msg){
 case 0x312:if(w==70)toggle();else if(w==71||w==72)advance(w==71?-1:1,0);return 0;
 case 0x10:if(autoTray&&!hidden){hide();return 0;}break;
 case 2:
  if(videoWindow){resumeMusic=0;DestroyWindow(videoWindow);}
  if(overlay)DestroyWindow(overlay);
  cancelDownloads();clearQR();wipe(session,sizeof session);
  if(active())dirty=1;
  saveState();closeAudio();forgetArt();
  if(trayActive)Shell_NotifyIconW(2,&tray);
  PostQuitMessage(0);return 0;
 case 5:
  if(w!=1){
   width=((int)(W)l*96+dpi-1)/dpi;height=((int)(W)(l>>16)*96+dpi-1)/dpi;
   if(window){layout();rebuild();refresh();}
  }
  return 0;
 case 0x24:{
  Limits *v=(Limits*)l;Rect r={0,0,px(920),px(618)};AdjustWindowRect(&r,0xcf0000,0);
  v->mintrack=(Point){r.r-r.x,r.b-r.y};return 0;
 }
 case 15:{Paint ps;H d=BeginPaint(h,&ps);if(window&&bar>0)paint(d,ps.area.y>=px(bar)&&barHits>0);EndPaint(h,&ps);return 0;}
 case 20:return 1;
 case 0x133:SetTextColor((H)w,ink);SetBkColor((H)w,panel);return (L)editBrush;
 case 0x111:
  if((H)l==windowEdit&&(w>>16)==0x300){
   GetWindowTextW(windowEdit,keyword,LEN(keyword));
   if(view==LIBRARY){top=0;rebuild();}refresh();
  }return 0;
 case 0x100:keys(w,l);return 0;
 case 0x113:tick();return 0;
 case 0x319:{
  int cmd=(int)(l>>16)&0xfff;
  if(cmd==11 || cmd==12){advance(cmd==11?1:-1,0);return 1;}
  if(cmd==14){toggle();return 1;}
  break;
 }
 case 0x205:{
  int y=(short)(l>>16)*96/dpi;
  if(rowsView()&&y>=207&&y<207+visible*49)editQueue(top+(y-207)/49);
  return 0;
 }
 case 0x201:case 0x200:{
  int old=targetAt();mx=(short)l*96/dpi;my=(short)(l>>16)*96/dpi;int id=targetAt();
  if(msg==0x201){if(!id)SetFocus(window);action(id);}
  else if(drag)slide(mx);
  else if(old!=id)refresh();
  SetCursor(id?hand:arrow);return 0;
 }
 case 0x202:if(drag){slide((short)l*96/dpi);drag=0;ReleaseCapture();}return 0;
 case 0x215:drag=0;return 0;
 case 0x20A:{
  int dir=(short)(w>>16)>0?-1:1;
  if(my>=bar)changeVolume(volume-dir*4);
  else if(rowsView()){top=clamp(top+dir*3,max(0,viewCount-visible));refresh();}
  return 0;
 }
 case 0x233:{
  H drop=(H)w;U n=DragQueryFileW(drop,~0u,0,0);importCount=0;
  for(U i=0;i<n&&importCount<MAX_QUEUE;i++){
   if(DragQueryFileW(drop,i,0,0)>=MAX_PATH_CHARS||!DragQueryFileW(drop,i,browseFile,LEN(browseFile)))continue;
   U attr=GetFileAttributesW(browseFile);if(attr==~0u)continue;
   if(attr&16)scan(browseFile,0);else appendLocal(browseFile);
  }
  DragFinish(drop);finishImport();return 0;
 }
 case 0x8001:
  if(w==generation && player){
   if(l)advance(1,1);
   else if(active()&&isOnline(st.now)&&usingDisk&&!offline){
    usingDisk=0;closeAudio();resolving=launch(STREAM,now()->id,playRev);refresh();
   }
   else if(active()&&isOnline(st.now)&&!triedOuter&&!offline){playOuter();refresh();}
   else {closeAudio();failed=1;toast(L"加载失败，请检查网络、播放权限或音频格式");}
  }return 0;
 case 0x8002:delivered((U)w);return 0;
 case 0x8003:
  if(l==0x202||l==0x203)restore();else if(l==0x205)trayMenu();
  return 0;
 }
 return DefWindowProcW(h,msg,w,l);
}
static void error(Str msg){MessageBoxW(0,msg,L"YesPlayMusic Next",16);ExitProcess(1);}
static H makeIcon(void){
 static U pixels[1024];static Byte mask[128];
 for(int y=0;y<32;y++)for(int x=0;x<32;x++){
  int on=0;
  for(int i=0;i<4;i++){
   int sz=(int[]){10,20,14,8}[i];if(x>=7+i*5&&x<10+i*5&&y>=16-sz/2&&y<16+sz/2)on=1;
  }
  int dx=max(0,max(8-x,x-23)),dy=max(0,max(8-y,y-23));
  pixels[y*32+x]=(dx*dx+dy*dy>66)?0:on?0xffffffff:0xff325be6;
 }
 return CreateIcon(instance,32,32,1,32,mask,(Byte*)pixels);
}
static void initUI(void){
 H screen=GetDC(0);dpi=GetDeviceCaps(screen,88);ReleaseDC(0,screen);
 if(dpi<72)dpi=96;
 int sw=GetSystemMetrics(0),sh=GetSystemMetrics(1);
 if(sw<px(940)||sh<px(720))dpi=max(60,min(sw*96/960,sh*96/730));
 int sizes[]={12,14,15,19,24,29,38,18,20,13};
 for(int i=0;i<LEN(sizes);i++){
  fonts[i]=CreateFontW(-px(sizes[i]),0,0,0,i==1||i==7?400:700,0,0,0,1,0,0,5,0,
   i==7?L"Segoe MDL2 Assets":i==8?L"Segoe UI":L"Microsoft YaHei UI");
 }
 instance=GetModuleHandleW(0);appIcon=makeIcon();
 arrow=LoadCursorW(0,(Str)32512);hand=LoadCursorW(0,(Str)32649);
 Class cls={0,proc,0,0,instance,appIcon,arrow,0,0,L"YesPlayMusicNextV2"};
 if(!RegisterClassW(&cls))error(L"窗口初始化失败。");
 U style=0x02cf0000;
 width=min(1120,sw*96/dpi-32);height=min(776,sh*96/dpi-106);
 Rect r={0,0,px(width),px(height)};AdjustWindowRect(&r,style,0);
 int w=r.r-r.x,h=r.b-r.y;
 window=CreateWindowExW(0,cls.name,L"YesPlayMusic Next  ·  0.4",style,(sw-w)/2,(sh-h)/2,w,h,0,0,instance,0);
 if(!window)error(L"无法打开播放器窗口。");
 theme();layout();
 windowEdit=CreateWindowExW(0,L"EDIT",L"",0x50010080,0,0,1,1,window,(H)10,instance,0);
 SendMessageW(windowEdit,0x30,(Q)fonts[1],1);SendMessageW(windowEdit,0xc5,LEN(keyword)-1,0);
 SendMessageW(windowEdit,0x1501,0,(L)L"搜索歌曲、歌手或歌单链接");
 layout();rebuild();
 if(active())prepare(st.now,0,st.resume);
 if(hotkeys)bindKeys(1);
 DragAcceptFiles(window,1);SetTimer(window,1,250,0);ShowWindow(window,1);
}
static void commandLine(void){
 int argc=0;W **argv=CommandLineToArgvW(GetCommandLineW(),&argc);if(!argv)return;
 importCount=0;
 for(int i=1;i<argc&&importCount<MAX_QUEUE;i++){
  Str arg=argv[i];
  if(((arg[0]|32)<'a')||((arg[0]|32)>'z')||arg[1]!=':'||arg[2]!='\\')continue;
  U attr=GetFileAttributesW(arg);
  if(attr==~0u)continue;
  if(attr&16)scan(arg,0);else appendLocal(arg);
 }
 LocalFree(argv);if(importCount)finishImport();
}
void start(void){
 H singleton=CreateMutexW(0,0,L"Local\\YesPlayMusicNextLibraryV2");
 if(singleton&&GetLastError()==183)error(L"已有原生播放器在运行，请检查任务栏或系统托盘。");

 SetProcessDPIAware();
 if(CoInitializeEx(0,2)<0)error(L"无法初始化 COM。");
 H libMF=LoadLibraryExW(L"mfplay.dll",0,0x800);
 if(libMF)createPlayer=(CreatePlayer)GetProcAddress(libMF,"MFPCreateMediaPlayer");
 if(!createPlayer)error(L"请先安装 Windows 媒体功能包（Media Feature Pack）。");
 GdiInit gd={1,0,0,1};GdiplusStartup(&gdip,&gd,0);
 loadState();
#ifdef WITH_RUNTIME
 startAPI();
#endif
 loadWatches();landscape(hero,1152,256,0);for(int i=0;i<5;i++)landscape(sleeve[i],240,240,i+1);
 initUI();commandLine();Msg m;
 while(GetMessageW(&m,0,0,0)>0){
  if(m.hwnd==windowEdit&&m.msg==0x100){
   if(m.w==13){submit();continue;}
   if(m.w==27){SetFocus(window);continue;}
   if(m.w=='A'&&GetKeyState(17)<0){SendMessageW(windowEdit,0xb1,0,-1);continue;}
  }
  TranslateMessage(&m);DispatchMessageW(&m);
 }
 for(int i=0;i<LEN(fonts);i++)DeleteObject(fonts[i]);
 DeleteObject(editBrush);DestroyIcon(appIcon);if(gdip)GdiplusShutdown(gdip);
 CoUninitialize();ExitProcess(0);
}

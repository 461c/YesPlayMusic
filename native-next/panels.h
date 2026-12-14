enum {
 AC_ACCOUNT=130,AC_LOGIN,AC_RESTORE,AC_LOGOUT,AC_MINE,AC_DAILY,AC_FM,
 AC_CLOUD,AC_RANK,AC_ALBUMS,AC_ARTISTS,AC_VIDEOS,AC_REC,AC_SIGN,
 AC_MORE,AC_NEXT,AC_PREV,AC_FILTER,AC_DISCOVER,AC_LOCAL,AC_OFFLINE,
 AC_BATCH,AC_PLAYBACK,AC_GENERAL,AC_QUALITY,AC_TRANSLATE,AC_SIZE,
 AC_AUTOTRAY,AC_HOTKEYS,AC_SLEEP,AC_AUTO,AC_CAP,AC_OPENDIR,AC_CANCEL,
 AC_SCROBBLE,AC_MINI,AC_PIN,AC_LYRICS,AC_FILE,AC_IMPORT,AC_EXPORT,
 AC_ADVANCED,AC_LOCALONLY,AC_OPTIONS,AC_NEWLIST,AC_RELOAD,AC_BACK,AC_WATCH
};
static int settingsTab,pinned,mini,desktopLyrics;
static H overlay;
static int rowsView(void){return (view>=LIBRARY&&view<=RESULTS)||view==OFFLINE;}
static int isCards(void){return view==RESULTS&&collection(resultKind);}
static void accountPage(void){
 int x=(width-826)/2,y=92;
 text(x,y,340,49,L"网易云账号",5,ink,0);
 button(AC_WATCH,x+562,y+4,130,36,L"本机关注",0);
 button(AC_BACK,x+709,y+4,112,36,L"返回首页",0);
 int h=min(406,bar-166);
 fill(x,158,316,h,18,panel);
 if(qrImage){
  int a=min(h-97,222),b=x+(316-a)/2;
  fill(b-6,176,a+12,a+12,6,WHITE);
  H graphics=0;
  if(!GdipCreateFromHDC(dc,&graphics)){
   GdipSetInterpolationMode(graphics,5);
   GdipDrawImageRectI(graphics,qrImage,px(b),px(182),px(a),px(a));
   GdipDeleteGraphics(graphics);
  }
  text(x+10,188+a,296,38,authStatus,1,ink,1);
  button(AC_LOGIN,x+100,158+h-45,116,34,L"刷新二维码",0);
 }else{
  picture(x+109,182,98,98,22,2);
  text(x+12,291,292,38,*nick?nick:L"扫码连接账号",4,ink,1);
  if(*userId){
   wsprintfW(label,L"用户 ID  %s",userId);text(x+12,330,292,28,label,1,mutedText,1);
   button(AC_LOGOUT,x+80,158+h-66,156,40,L"退出并忘记登录",0);
  }else{
#ifdef WITH_RUNTIME
   if(managed)put(label,livePort()?L"内置 API · 已连接":apiStarting()?L"正在启动…":L"内置 API 不可用");
   else
#endif
   wsprintfW(label,L"本地服务  127.0.0.1:%d",apiPort);
   text(x+10,332,296,28,label,1,mutedText,1);
   button(AC_LOGIN,x+23,158+h-69,128,41,L"扫码登录",1);
   button(AC_RESTORE,x+162,158+h-69,130,41,L"恢复登录",0);
  }
 }
 int r=x+348;
 Str names[]={L"我的歌单",L"每日推荐",L"私人 FM",L"音乐云盘",L"听歌排行",L"收藏专辑",L"收藏歌手",L"收藏 MV",L"推荐歌单",L"每日签到",L"新建歌单",L"离线音乐"};
 int actions[]={AC_MINE,AC_DAILY,AC_FM,AC_CLOUD,AC_RANK,AC_ALBUMS,AC_ARTISTS,AC_VIDEOS,AC_REC,AC_SIGN,AC_NEWLIST,AC_LOCAL};
 text(r,158,475,35,L"账号曲库",4,ink,0);
 int step=(h-115)/4;
 for(int i=0;i<12;i++)button(actions[i],r+(i%3)*162,209+(i/3)*step,150,step-10,names[i],0);
 text(r,158+h-61,478,27,*authStatus?authStatus:
#ifdef WITH_RUNTIME
 managed?apiStatus():
#endif
 L"登录前请先启动配套的本地 API 服务。",1,accent,0);
 text(r,158+h-31,480,27,L"本机喜欢与云端分开管理，右键歌曲可操作云端。",1,mutedText,0);
}
static void extraSettings(int x,int step){
 Str titles1[]={L"播放音质",L"歌词翻译",L"歌词字号",L"定时暂停",L"关闭窗口时",L"全局快捷键"};
 Str info1[]={L"实际音质取决于账号权益、音源与解码器",L"显示服务提供的时间轴译文",L"调整当前歌词行的字号",L"到期暂停播放，不关闭电脑",L"收至托盘后，右键托盘图标可完全退出",L"Ctrl + Alt + 方向键切歌，Ctrl + Alt + 空格播放或暂停"};
 int actions1[]={AC_QUALITY,AC_TRANSLATE,AC_SIZE,AC_SLEEP,AC_AUTOTRAY,AC_HOTKEYS};
 Str sizes[]={L"小",L"标准",L"大"};
 W timerText[40];
 if(sleepMinutes)wsprintfW(timerText,L"%d 分钟",sleepMinutes);else put(timerText,L"关闭");
 Str labels1[]={qualities[quality],translate?L"开启":L"关闭",sizes[lyricSize],timerText,autoTray?L"收至托盘":L"直接退出",hotkeys?L"开启":L"关闭"};
 Str titles2[]={L"离线模式",L"自动离线保存",L"缓存容量上限",L"下载任务",L"听歌记录",L"存储目录"};
 Str info2[]={L"不发起新的在线请求，仅播放本地与离线曲目",L"仅限 API 提供下载授权的歌曲，默认关闭",L"达到限额即停止，不自动删除已保存歌曲",L"点击停止当前任务并清空待下载列表",L"向已登录账号提交播放记录，默认关闭",L"查看本机曲库、配置和离线音频目录"};
 int actions2[]={AC_OFFLINE,AC_AUTO,AC_CAP,AC_CANCEL,AC_SCROBBLE,AC_OPENDIR};
 W cap[40],progress[40];wsprintfW(cap,L"%d MiB",cacheMB);
 if(downloads)wsprintfW(progress,L"%d / %d  停止",dlHead,downloads);else put(progress,L"无任务");
 Str labels2[]={offline?L"开启":L"关闭",autoCache?L"开启":L"关闭",cap,progress,scrobbleEnabled?L"开启":L"关闭",L"打开目录"};
 int a=settingsTab==1;
 for(int i=0;i<6;i++){
  int y=153+i*step;fill(x,y,760,1,0,rule);
  text(x+3,y+3,420,step/2,a?titles1[i]:titles2[i],2,ink,0);
  text(x+3,y+step/2-1,587,step/2,a?info1[i]:info2[i],1,mutedText,0);
  button(a?actions1[i]:actions2[i],x+612,y+(step-36)/2,145,36,a?labels1[i]:labels2[i],0);
 }
}

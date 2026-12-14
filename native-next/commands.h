static int popup(Str *items,int n){
 Point p;GetCursorPos(&p);H menu=CreatePopupMenu();
 for(int i=0;i<n;i++)if(items[i]&&*items[i])AppendMenuW(menu,0,i+1,items[i]);
 int cmd=TrackPopupMenu(menu,0x102,p.x,p.y,0,window,0);DestroyMenu(menu);return cmd-1;
}
#include "watchmenu.h"
static void discovery(void){
 Str items[]={L"搜索歌曲",L"搜索歌手",L"搜索专辑",L"搜索歌单",L"搜索用户",L"搜索 MV",
  L"热门歌单",L"新碟上架",L"新歌速递",L"账号与每日推荐",L"离线音乐",L"浮动播放器",L"桌面歌词",L"置顶主窗口",L"本机关注名单",L"音频输出设备…"};
 int types[]={SEARCH,FIND_ARTISTS,FIND_ALBUMS,FIND_LISTS,FIND_USERS,FIND_VIDEOS,TOP_LISTS,NEW_ALBUMS,NEW_SONGS};
 int n=popup(items,LEN(items));if(n<0)return;
 if(n<LEN(types)){GetWindowTextW(windowEdit,keyword,LEN(keyword));page(types[n],n<6?keyword:L"");}
 if(n==9)navigate(ACCOUNT);
 if(n==10)navigate(OFFLINE);
 if(n==11||n==12)floating(n==11);
 if(n==14)people();
 if(n==15)ShellExecuteW(window,L"open",L"ms-settings:apps-volume",0,0,1);
 if(n==13){pinned=!pinned;SetWindowPos(window,(H)(L)(pinned?-1:-2),0,0,0,0,3);toast(pinned?L"已置顶":L"取消置顶");}
}
static void saveCurrentList(void){
 if(!requireLocal()||isCards())return;
 if(MessageBoxW(window,L"将当前列表中具有下载权限的在线歌曲按顺序保存到本机？",L"批量离线保存",0x124)!=6)return;
 for(int i=0;i<viewCount;i++){
  Song *s=rowSong(i);if(!*s->id)continue;
  if(view!=RESULTS||remember(s)>=0)enqueue(s->id);
 }
 nextDownload();toast(downloads?L"已开始离线保存":L"没有待保存的在线歌曲");
}
static void fileMenu(void){
 Str items[]={L"导入 M3U8 队列",L"导出当前播放队列",L"查看离线音乐",L"批量离线保存当前列表",L"导入本地文件",L"打开存储目录",L"控制下载任务",L"本地曲库筛选"};
 int n=popup(items,LEN(items));
 if(n==0||n==1)portable(n==1);
 if(n==2)navigate(OFFLINE);
 if(n==3)saveCurrentList();
 if(n==4)choose();
 if(n==5)ShellExecuteW(window,L"open",baseDir,0,0,1);
 if(n==6){settingsTab=2;navigate(OPTIONS);}
 if(n==7){navigate(LIBRARY);SetFocus(windowEdit);}
}
static void detailMenu(void){
 int list=resultKind==LIST,artist=resultKind==BY_ARTIST,album=resultKind==BY_ALBUM;
 Str items[]={L"刷新",L"发现音乐",!isCards()?L"整页离线保存":0,artist?L"歌手专辑":0,artist?L"歌手 MV":0,
  artist?L"相似歌手":0,(list||artist||album)?L"云端收藏":0,(list||artist||album)?L"取消云端收藏":0,
  list&&resultCount?L"心动模式":0,list?L"删除我创建的云端歌单":0,L"账号与歌单",L"打开网易云原页面",resultKind==BY_USER?L"加入本机关注":0,resultKind==BY_USER?L"听歌排行":0,resultKind==BY_USER?L"关注列表":0,resultKind==BY_USER?L"粉丝列表":0};
 int k=popup(items,LEN(items));if(k<0)return;
 if(k==0)allPage(resultKind,resultQuery,pageOffset,L"");
 if(k==1)discovery();
 if(k==2)saveCurrentList();
 if(k==3)page(ARTIST_ALBUMS,resultQuery);
 if(k==4)page(ARTIST_VIDEOS,resultQuery);
 if(k==5)page(SIMILAR,resultQuery);
 if(k==6||k==7){
  int op=list?(k==6?SUBSCRIBE:UNSUBSCRIBE):artist?(k==6?BOOKMARK_ARTIST:UNBOOKMARK_ARTIST):(k==6?BOOKMARK_ALBUM:UNBOOKMARK_ALBUM);
  mutate(op,resultQuery,L"",k==6?L"将当前内容收藏到网易云账号？":L"从网易云账号取消收藏当前内容？");
 }
 if(k==8)allPage(INTELLIGENCE,results[0].id,0,resultQuery);
 if(k==9){
  wsprintfW(label,L"从网易云账号永久删除歌单 ID %s？该操作无法撤销。",resultQuery);
  mutate(DELETE_LIST,resultQuery,L"",label);
 }
 if(k==10)navigate(ACCOUNT);
 if(k==12)pinUser(resultQuery,*viewUser?viewUser:resultQuery);
 if(k>=13&&k<=15)page(k==13?USER_HISTORY:k==14?FOLLOWING:FANS,resultQuery);
 if(k==11){
  Str kind=list?L"playlist":artist?L"artist":album?L"album":resultKind==BY_USER?L"user/home":L"song";
  Str id=digits(resultQuery)?resultQuery:(active()?now()->id:L"");
  if(!digits(id)){toast(L"当前页面没有可用链接");return;}
  wsprintfW(label,L"https://music.163.com/#/%s?id=%s",kind,id);
  ShellExecuteW(window,L"open",label,0,0,1);
 }
}
static void setOffline(void){
 offline=!offline;setPref(L"offline",offline);
 if(offline){
  taskRev++;cancelDownloads();searchRev++;playRev++;cancelQR();loadingLyrics=resolving=searching=0;
  for(int i=0;i<LEN(pending);i++){releaseJob(pending[i]);pending[i]=0;}
  if(active()&&isOnline(st.now)&&!usingDisk){closeAudio();failed=1;}
  navigate(OFFLINE);
 }
 toast(offline?L"已进入离线模式":L"已恢复在线功能");
}
static void extraAction(int id){
 if(id==AC_WATCH){people();return;}
 if(id==AC_ACCOUNT){navigate(ACCOUNT);return;}
 if(id==AC_LOGIN||id==AC_RESTORE){startLogin(id==AC_RESTORE);return;}
 if(id==AC_LOGOUT){
  if(MessageBoxW(window,L"清除本机登录凭据并断开当前账号？",L"退出登录",0x124)==6){logoutUser(1);toast(L"已退出本机登录");}
  return;
 }
 if(id>=AC_MINE&&id<=AC_SIGN){
  if(!requireUser())return;
  int kinds[]={BY_USER,DAILY,FM,CLOUD,USER_HISTORY,USER_ALBUMS,USER_ARTISTS,USER_VIDEOS,RECOMMENDED,SIGNIN};
  int kind=kinds[id-AC_MINE];
  if(kind==SIGNIN){mutate(SIGNIN,L"",L"",L"为当前账号进行每日签到？");return;}
  fmRequest=kind==FM;
  if(kind==BY_USER)put(viewUser,nick);
  page(kind,kind==USER_HISTORY||kind==BY_USER?userId:L"");return;
 }
 if(id==AC_NEWLIST){
  GetWindowTextW(windowEdit,keyword,LEN(keyword));
  if(!*keyword||len(keyword)>40){toast(L"请先在顶部搜索框输入 1 至 40 字的歌单名，再点击新建");SetFocus(windowEdit);return;}
  wsprintfW(label,L"在云端新建私密歌单“%s”？",keyword);mutate(NEW_LIST,keyword,L"",label);return;
 }
 if(id==AC_GENERAL||id==AC_PLAYBACK||id==AC_ADVANCED){settingsTab=id==AC_GENERAL?0:id==AC_PLAYBACK?1:2;return;}

 if(id==AC_BACK)navigate(HOME);
 if(id==AC_DISCOVER)discovery();
 if(id==AC_FILE)fileMenu();
 if(id==AC_MORE)detailMenu();
 if(id==AC_LOCAL)navigate(OFFLINE);
 if(id==AC_LYRICS)floating(0);
 if(id==AC_NEXT||id==AC_PREV)allPage(resultKind,resultQuery,max(0,pageOffset+(id==AC_NEXT?1:-1)*(resultKind==LIST?300:60)),L"");
 if(id==AC_QUALITY){int k=popup(qualities,LEN(qualities));if(k>=0){quality=k;setPref(L"quality",quality);toast(L"下次在线加载时生效");}}
 if(id==AC_TRANSLATE){translate=!translate;setPref(L"translation",translate);}
 if(id==AC_SIZE){lyricSize=(lyricSize+1)%3;setPref(L"lyricSize",lyricSize);}
 if(id==AC_AUTOTRAY){autoTray=!autoTray;setPref(L"autoTray",autoTray);}
 if(id==AC_HOTKEYS)bindKeys(!hotkeys);
 if(id==AC_OFFLINE)setOffline();
 if(id==AC_SLEEP){
  Str items[]={L"关闭",L"15 分钟",L"30 分钟",L"45 分钟",L"60 分钟",L"90 分钟"};
  int values[]={0,15,30,45,60,90};int k=popup(items,LEN(items));
  if(k>=0){sleepMinutes=values[k];sleepUntil=GetTickCount()+60000*sleepMinutes;}
 }
 if(id==AC_CAP){
  Str items[]={L"512 MiB",L"1 GiB",L"2 GiB",L"4 GiB",L"8 GiB",L"16 GiB"};
  int k=popup(items,LEN(items));if(k>=0){cacheMB=512<<k;setPref(L"cacheMB",cacheMB);}
 }
 if(id==AC_AUTO){if(!autoCache&&!requireLocal())return;autoCache=!autoCache;setPref(L"autoCache",autoCache);}
 if(id==AC_SCROBBLE){if(!scrobbleEnabled&&!requireUser())return;scrobbleEnabled=!scrobbleEnabled;setPref(L"scrobble",scrobbleEnabled);}
 if(id==AC_CANCEL){cancelDownloads();toast(L"下载队列已停止");}
 if(id==AC_OPENDIR)ShellExecuteW(window,L"open",baseDir,0,0,1);
}

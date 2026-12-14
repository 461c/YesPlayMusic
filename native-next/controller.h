static void layout(void);
static void cancelQR(void);
static void navigate(int page){
 if(view==ACCOUNT&&page!=ACCOUNT){
  if(!*userId)wipe(session,sizeof session);
  cancelQR();
 }
 if(page==WORDS && view!=WORDS)previousView=view;
 view=page;top=0;SetFocus(window);layout();rebuild();
 if(page==QUEUE)top=clamp(st.qindex-2,max(0,st.qlen-visible));
 refresh();
}
static Job *jobs[16];
// Two running requests and one replaceable pending request per purpose.
static Job *pending[8];
static int bucket(int kind){
 if(kind<=SONG||(kind>=FIRST_PAGE&&kind<LAST_PAGE))return 0;
 if(kind<=COVER)return kind-SONG;
 if(kind<=PROFILE)return 4;
 if(kind==DOWNLOAD)return 5;
 return kind==PLAYLOG||kind==MV_URL?7:6;
}
static int dispatchJob(Job *j,int group){
 for(int i=group*2;i<group*2+2;i++){
  if(jobs[i])continue;
  jobs[i]=j;j->slot=i;
  H thread=CreateThread(0,0,worker,j,0,0);
  if(!thread){jobs[i]=0;releaseJob(j);return 0;}
  CloseHandle(thread);return 1;
 }
 releaseJob(pending[group]);pending[group]=j;return 1;
}
static int launchEx(int kind,Str q,U token,Str other,int offset){
 if(offline)return 0;
 Job *j=alloc(sizeof(Job));if(!j)return 0;
 j->kind=kind;j->local=st.local;j->token=token;put(j->query,q);
 j->quality=quality;j->limit=cacheMB;j->offset=offset;put(j->other,other);
 if(st.local && kind!=COVER && kind!=QKEY && kind!=QIMAGE && kind!=QCHECK)put(j->cookie,session);
 return dispatchJob(j,bucket(kind));
}
static int launch(int kind,Str q,U token){return launchEx(kind,q,token,L"",0);}
#include "services.h"
static void search(int kind,Str q){page(kind,q);}
static void submit(void){
 GetWindowTextW(windowEdit,keyword,LEN(keyword));
 int n=len(keyword);while(n&&keyword[n-1]<=32)keyword[--n]=0;
 Str q=ws(keyword);
 if(!*q){navigate(LIBRARY);return;}
 if(prefix(q,L"本地:")){q=ws(q+3);str(keyword,q,LEN(keyword));navigate(LIBRARY);return;}
 if(prefix(q,L"歌单:")||prefix(q,L"歌单：")){search(LIST,ws(q+3));return;}
 if(prefix(q,L"歌曲:")){search(SONG,ws(q+3));return;}
 if(prefix(q,L"歌手:")){page(FIND_ARTISTS,ws(q+3));return;}
 if(prefix(q,L"专辑:")){page(FIND_ALBUMS,ws(q+3));return;}
 if(prefix(q,L"用户:")){
  Str name=ws(q+3);put(viewUser,name);page(digits(name)?BY_USER:FIND_USERS,name);return;
 }
 if(prefix(q,L"MV:")){page(FIND_VIDEOS,ws(q+3));return;}
 if(contains(q,L"music.163.com/")){
  int kind=contains(q,L"playlist")?LIST:contains(q,L"artist")?BY_ARTIST:contains(q,L"album")?BY_ALBUM:contains(q,L"user/home")?BY_USER:SONG;
  for(;*q;q++)if(prefix(q,L"id=")&&number(q[3])){
   W id[24];int k=0;q+=3;while(number(*q)&&k<23)id[k++]=*q++;id[k]=0;search(kind,id);return;
  }
 }
 search(SEARCH,q);
}
static int triedOuter;
static void playOuter(void){
 W url[128];triedOuter=1;
 wsprintfW(url,L"https://music.163.com/song/media/outer/url?id=%s.mp3",now()->id);
 startAudio(url);
}
static void choose(void);
static void prepare(int n,int autoplay,L resume){
 if(videoWindow){resumeMusic=0;DestroyWindow(videoWindow);}
 reportPlay();loggedPlay=0;translations=0;usingDisk=0;
 for(int i=1;i<4;i++){releaseJob(pending[i]);pending[i]=0;}
 playRev++;triedOuter=0;resolving=loadingLyrics=0;forgetArt();closeAudio();lineCount=0;currentLine=-1;
 st.now=n;pendingSeek=resume;elapsed=resume;
 if(!active())return;
 Track *t=&lib[n];Song *s=&t->song;
 if(autoplay){t->recent=++st.lastPlayed;dirty=1;}
 if(*s->id){
  if(autoplay){
   W saved[480];
   if(cachedFile(s->id,saved,LEN(saved))){
    usingDisk=1;startAudio(saved);localLyrics(saved);readTranslation(s->id);
    if(failed&&!offline){usingDisk=0;failed=0;}
   }
   if(!usingDisk&&offline){failed=1;toast(L"当前歌曲尚未离线保存");}
   if(!usingDisk&&!offline)resolving=launch(STREAM,s->id,playRev);
   if(!usingDisk&&!offline&&!resolving){failed=1;toast(L"请求繁忙，请稍后重试");}
   if(!offline&&autoCache&&st.local&&!usingDisk){enqueue(s->id);nextDownload();}
   loadingLyrics=launch(LYRIC,s->id,playRev);
   if(*s->art)launch(COVER,s->art,playRev);
  }
 }else{
  if(autoplay)startAudio(t->path);
  localLyrics(t->path);localArt(t);
 }
 duration=(L)s->seconds*10000000;
 rebuild();refresh();
}
static void playRow(int row){
 if(row<0||row>=viewCount)return;
 if(view==RESULTS&&collection(resultKind)){openItem(row);return;}
 if(view!=QUEUE){
  fmPlaying=view==RESULTS&&resultKind==FM;
  if(view==RESULTS&&resultKind==LIST)put(queueList,resultQuery);else *queueList=0;
 }
 buildQueue(row);
 if(row>=st.qlen){toast(L"曲库已满，请先整理音乐库");return;}
 prepare(queue[row],1,0);
}
static void advance(int direction,int automatic){
 if(!st.qlen)return;
 int i=st.qindex,n=st.qlen;
 if(fmPlaying&&direction>0&&i==n-1&&st.mode!=ONE&&*userId&&!offline){
  fmRequest=1;page(FM,L"");return;
 }
 if(st.mode==RANDOM&&n>1){
  seed=noise(seed+GetTickCount());i=(i+1+(int)(seed%(n-1)))%n;
 }else if(!automatic||st.mode!=ONE)i=(i+direction+n)%n;
 if(offline){
  int checked=0;
  while(checked<n&&isOnline(queue[i])&&!cached(lib[queue[i]].song.id)){
   i=(i+(direction<0?-1:1)+n)%n;checked++;
  }
  if(checked==n){toast(L"队列中没有可离线播放的歌曲");return;}
 }
 st.qindex=i;prepare(queue[i],1,0);
 if(view==QUEUE)top=clamp(i-2,max(0,n-visible));
}
static void toggle(void){
 if(resolving){toast(L"正在获取播放地址…");return;}
 if(!active()){if(st.qlen)advance(0,0);else choose();return;}
 if(!player||failed){prepare(st.now,1,failed?0:elapsed);return;}
 if(playing)(*player)->pause(player);else (*player)->play(player);
}
static void delivered(U i){
 if(i>=LEN(jobs)||!jobs[i]||!__atomic_load_n(&jobs[i]->ready,__ATOMIC_ACQUIRE))return;
 Job *j=jobs[i];jobs[i]=0;
 if(bucket(j->kind)>=4)handleExtra(j);
 else if(bucket(j->kind)==0 && j->token==searchRev){
  searching=0;resultCount=j->n;
  if(resultCount)copy(results,j->payload,resultCount*sizeof(Song));
  else put(statusText,j->local?L"无结果，请检查本地服务或切换至公开接口":L"未获取到歌曲，请尝试其他关键词或切换音乐源");
  if(view==RESULTS){top=0;rebuild();}
  if(j->kind==FM&&fmRequest&&resultCount&&view==RESULTS)playRow(0);
  fmRequest=0;
 }else if(j->token==playRev && active()){
  if(j->kind==STREAM){
   resolving=0;
   if(j->n)startAudio(j->url);
   if(!j->n||failed)playOuter();
   if(failed)toast(L"无法播放此歌曲，请检查权限、网络或媒体解码器");
  }else if(j->kind==LYRIC){
   loadingLyrics=0;
   if(j->n)translations=j->translated;
   if(j->n&&translations)copy(translated,(Line*)j->payload+MAX_LRC,translations*sizeof(Line));
   if(j->n)lineCount=j->n;
   if(j->n){copy(lines,j->payload,lineCount*sizeof(Line));storeCurrentLyrics();}
   currentLine=lineAt(lines,lineCount,(int)(elapsed/10000));
  }else if(j->kind==COVER&&j->n)setImage(j->payload,j->n);
 }
 int group=bucket(j->kind);
 releaseJob(j);
 if(pending[group]){
  Job *next=pending[group];pending[group]=0;
  if(!dispatchJob(next,group)){
   if(group==1){resolving=0;failed=1;}
   if(group==2)loadingLyrics=0;
   if(group==4){authBusy=0;put(authStatus,L"请求失败，请重试");}
   if(!group){searching=0;put(statusText,L"请求启动失败");}
  }
 }
 refresh();
}
static void finishImport(void){
 if(!importCount){toast(L"未找到可加入的音频文件，或音乐库已满");return;}
 fmPlaying=0;*queueList=0;copy(queue,imported,importCount*sizeof(int));st.qlen=importCount;st.qindex=0;dirty=1;
 *keyword=0;SetWindowTextW(windowEdit,L"");navigate(QUEUE);prepare(queue[0],1,0);
 wsprintfW(label,L"已加入播放队列  ·  %d 首",importCount);toast(label);
}
static void choose(void){
 static const W filter[]=L"音乐文件\0*.mp3;*.flac;*.wav;*.m4a;*.aac;*.wma;*.ogg;*.opus\0所有文件\0*.*\0";
 Open o={0};files[0]=0;o.size=sizeof o;o.owner=window;o.file=files;o.maxFile=LEN(files);o.filter=filter;
 o.caption=L"打开音乐 · 可多选";o.flags=0x80000|0x200|0x1000|8|4;
 if(!GetOpenFileNameW(&o))return;
 int n=len(files);W *p=files+n+1;importCount=0;
 if(o.offset<=n)appendLocal(files);
 else if(n<MAX_PATH_CHARS-2)while(*p&&importCount<MAX_QUEUE){
  put(browseFile,files);cat(browseFile,L"\\");if(cat(browseFile,p))appendLocal(browseFile);
  p+=len(p)+1;
 }
 finishImport();
}
static void folder(void){
 Browse b={0};b.owner=window;b.title=L"添加音乐文件夹（包含子文件夹）";b.flags=0x51;
 H id=SHBrowseForFolderW(&b);if(!id)return;
 int ok=SHGetPathFromIDListW(id,browseFile);CoTaskMemFree(id);
 if(ok){importCount=0;scan(browseFile,0);finishImport();}
}

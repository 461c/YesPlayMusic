static void layout(void);
static void navigate(int page){
 if(page==WORDS && view!=WORDS)previousView=view;
 view=page;top=0;SetFocus(window);layout();rebuild();
 if(page==QUEUE)top=clamp(st.qindex-2,max(0,st.qlen-visible));
 refresh();
}
static Job *jobs[8];
// Two running requests and one replaceable pending request per purpose.
static Job *pending[4];
static int bucket(int kind){return kind<=SONG?0:kind-SONG;}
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
static int launch(int kind,Str q,U token){
 Job *j=alloc(sizeof(Job));if(!j)return 0;
 j->kind=kind;j->local=st.local;j->token=token;put(j->query,q);
 return dispatchJob(j,bucket(kind));
}
static void search(int kind,Str q){
 if(!q||!*q){SetFocus(windowEdit);return;}
 if(kind!=SEARCH&&(!digits(q)||len(q)>22)){toast(L"请输入有效的网易云音乐 ID");return;}
 if(!launch(kind,q,searchRev+1)){toast(L"请求繁忙，请稍后重试");return;}
 searchRev++;searching=1;resultCount=0;put(lastSearch,q);
 put(statusText,L"正在连接音乐服务…");navigate(RESULTS);
}
static void submit(void){
 GetWindowTextW(windowEdit,keyword,LEN(keyword));
 int n=len(keyword);while(n&&keyword[n-1]<=32)keyword[--n]=0;
 Str q=ws(keyword);
 if(!*q){navigate(LIBRARY);return;}
 if(prefix(q,L"本地:")){q=ws(q+3);str(keyword,q,LEN(keyword));navigate(LIBRARY);return;}
 if(prefix(q,L"歌单:")||prefix(q,L"歌单：")){search(LIST,ws(q+3));return;}
 if(prefix(q,L"歌曲:")){search(SONG,ws(q+3));return;}
 if(contains(q,L"music.163.com/")){
  int kind=contains(q,L"playlist")?LIST:SONG;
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
 for(int i=1;i<4;i++){releaseJob(pending[i]);pending[i]=0;}
 playRev++;triedOuter=0;resolving=loadingLyrics=0;forgetArt();closeAudio();lineCount=0;currentLine=-1;
 st.now=n;pendingSeek=resume;elapsed=resume;
 if(!active())return;
 Track *t=&lib[n];Song *s=&t->song;
 if(autoplay){t->recent=++st.lastPlayed;dirty=1;}
 if(*s->id){
  if(autoplay){
   resolving=launch(STREAM,s->id,playRev);
   if(!resolving){failed=1;toast(L"请求繁忙，请稍后重试");}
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
 buildQueue(row);
 if(row>=st.qlen){toast(L"曲库已满，请先整理音乐库");return;}
 prepare(queue[row],1,0);
}
static void advance(int direction,int automatic){
 if(!st.qlen)return;
 int i=st.qindex,n=st.qlen;
 if(st.mode==RANDOM&&n>1){
  seed=noise(seed+GetTickCount());i=(i+1+(int)(seed%(n-1)))%n;
 }else if(!automatic||st.mode!=ONE)i=(i+direction+n)%n;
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
 if(j->kind<=SONG && j->token==searchRev){
  searching=0;resultCount=j->n;
  if(resultCount)copy(results,j->payload,resultCount*sizeof(Song));
  else put(statusText,j->local?L"无结果，请检查本地服务或切换至公开接口":L"未获取到歌曲，请尝试其他关键词或切换音乐源");
  if(view==RESULTS){top=0;rebuild();}
 }else if(j->token==playRev && active()){
  if(j->kind==STREAM){
   resolving=0;
   if(j->n)startAudio(j->url);
   if(!j->n||failed)playOuter();
   if(failed)toast(L"无法播放此歌曲，请检查权限、网络或媒体解码器");
  }else if(j->kind==LYRIC){
   loadingLyrics=0;lineCount=j->n;
   if(lineCount)copy(lines,j->payload,lineCount*sizeof(Line));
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
   if(!group){searching=0;put(statusText,L"请求启动失败");}
  }
 }
 refresh();
}
static void finishImport(void){
 if(!importCount){toast(L"未找到可加入的音频文件，或音乐库已满");return;}
 copy(queue,imported,importCount*sizeof(int));st.qlen=importCount;st.qindex=0;dirty=1;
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

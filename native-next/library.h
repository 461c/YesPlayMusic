enum {HOME,LIBRARY,FAVORITES,HISTORY,QUEUE,RESULTS,WORDS,OPTIONS,ACCOUNT,OFFLINE};
enum {LOOP,ONE,RANDOM};
typedef struct {
 U magic,version;
 int count,now,volume,mode,dark,local;
 U lastPlayed;
 L resume;
 int qlen,qindex;
} State;
static State st={.magic=0x594e5854,.version=2,.now=-1,.volume=70};
static Track lib[MAX_LIB];
static Song results[MAX_RESULTS];
static Line lines[MAX_LRC];
static int queue[MAX_QUEUE],order[MAX_LIB],viewCount,visible,top,view,previousView;
static int resultCount,lineCount,currentLine=-1,dirty,drag,muted,lastVolume=70;
static W stateFile[400],tempFile[400],browseFile[MAX_PATH_CHARS],files[65536];
static W keyword[180],lastSearch[180],notice[192],statusText[128],label[512];
static U noticeUntil,searchRev,playRev,seed;
static int searching,resolving,loadingLyrics;
static L pendingSeek;
static H windowEdit,instance;
static void refresh(void){InvalidateRect(window,0,0);}
static void toast(Str msg){put(notice,msg);noticeUntil=GetTickCount()+3400;refresh();}
static int active(void){return st.now>=0 && st.now<st.count;}
static Song *now(void){return active()?&lib[st.now].song:0;}
static int isOnline(int n){return lib[n].song.id[0]!=0;}
static int validSong(Song *s){
 return s->title[0]&&!s->id[LEN(s->id)-1]&&!s->title[LEN(s->title)-1]&&
  !s->artist[LEN(s->artist)-1]&&!s->album[LEN(s->album)-1]&&!s->art[LEN(s->art)-1]&&
  (!*s->id||digits(s->id))&&s->seconds>=0&&s->seconds<1000000;
}
static int readAll(H f,H p,U n){U got=0;return !n||(ReadFile(f,p,n,&got,0)&&got==n);}
static void loadState(void){
 W base[300];
 if(SHGetFolderPathW(0,0x1c,0,0,base)<0 || !cat(base,L"\\YesPlayMusicNext"))return;
 CreateDirectoryW(base,0);loadAPI(base);put(stateFile,base);cat(stateFile,L"\\library.v2");
 put(tempFile,base);cat(tempFile,L"\\library.tmp");
 H f=CreateFileW(stateFile,0x80000000,1,0,3,0x80,0);if(f==BAD)return;
 State s={0};
 int ok=readAll(f,&s,sizeof s)&&s.magic==st.magic&&s.version==2&&s.count>=0&&s.count<=MAX_LIB&&
  s.qlen>=0&&s.qlen<=MAX_QUEUE&&s.now>=-1&&s.now<s.count&&s.qindex>=0&&
  s.qindex<max(s.qlen,1)&&s.mode>=0&&s.mode<=RANDOM&&s.volume>=0&&s.volume<=100&&
  s.resume>=0&&s.resume<10000000000000LL&&readAll(f,lib,s.count*sizeof(Track))&&readAll(f,queue,s.qlen*sizeof(int));
 CloseHandle(f);
 for(int i=0;ok&&i<s.count;i++)ok=validSong(&lib[i].song)&&!lib[i].path[MAX_PATH_CHARS-1];
 for(int i=0;ok&&i<s.qlen;i++)ok=queue[i]>=0&&queue[i]<s.count;
 if(!ok){*stateFile=0;toast(L"曲库文件不完整，已停用写入以保护原数据");return;}
 st=s;volume=s.volume;elapsed=s.resume;
 if(active())duration=(L)now()->seconds*10000000;
}
static void saveState(void){
 if(!dirty||!*stateFile)return;
 H f=CreateFileW(tempFile,0x40000000,0,0,2,0x80,0);if(f==BAD)return;
 st.volume=muted?lastVolume:volume;st.resume=pendingSeek?pendingSeek:elapsed;
 int ok=writeAll(f,&st,sizeof st)&&writeAll(f,lib,st.count*sizeof(Track))&&writeAll(f,queue,st.qlen*sizeof(int));
 CloseHandle(f);
 if(ok&&MoveFileExW(tempFile,stateFile,9))dirty=0;
 else toast(L"无法保存音乐库，请检查目录权限");
}
static int findID(Str id){
 for(int i=0;i<st.count;i++)if(eq(lib[i].song.id,id))return i;
 return -1;
}
static int remember(Song *s){
 int i=findID(s->id);
 if(i<0){
  if(st.count==MAX_LIB)return -1;
  i=st.count++;zero(&lib[i],sizeof(Track));
 }
 copy(&lib[i].song,s,sizeof(Song));dirty=1;return i;
}
static void rebuild(void){
 viewCount=0;
 if(view==RESULTS)viewCount=resultCount;
 else if(view==QUEUE)viewCount=st.qlen;
 else for(int i=0;i<st.count;i++){
  Track *t=&lib[i];Song *s=&t->song;
  if(view==OFFLINE&&(!isOnline(i)||!cached(s->id)))continue;
  if(view==FAVORITES&&!t->liked)continue;
  if((view==HISTORY||view==HOME)&&!t->recent)continue;
  if(view==LIBRARY&&*keyword&&!contains(s->title,keyword)&&!contains(s->artist,keyword)&&!contains(s->album,keyword))continue;
  int j=viewCount++;
  if(view==HISTORY||view==HOME){
   while(j&&lib[order[j-1]].recent<t->recent){order[j]=order[j-1];j--;}
  }
  order[j]=i;
 }
 if(view==HOME&&!viewCount)for(int i=0;i<st.count;i++)order[viewCount++]=i;
 top=clamp(top,max(viewCount-visible,0));
}
static int rowIndex(int row){
 if(row<0||row>=viewCount)return -1;
 if(view==RESULTS)return findID(results[row].id);
 return view==QUEUE?queue[row]:order[row];
}
static Song *rowSong(int row){return view==RESULTS?&results[row]:&lib[rowIndex(row)].song;}
static void like(int i){
 if(i<0||i>=st.count){toast(L"曲库容量不足");return;}
 lib[i].liked=!lib[i].liked;dirty=1;
 toast(lib[i].liked?L"已添加到我喜欢的音乐":L"已取消喜欢");rebuild();
}
static void buildQueue(int row){
 if(view!=QUEUE){
  st.qlen=0;
  for(int n=0;n<viewCount && st.qlen<MAX_QUEUE;n++){
   int k=view==RESULTS?remember(&results[n]):order[n];
   if(k<0)break;
   queue[st.qlen++]=k;
  }
 }
 st.qindex=clamp(row,max(0,st.qlen-1));dirty=1;
}
static int playable(Str path){
 Str e=extOf(path);
 return same(e,L".mp3")||same(e,L".flac")||same(e,L".wav")||same(e,L".m4a")||
        same(e,L".aac")||same(e,L".wma")||same(e,L".ogg")||same(e,L".opus");
}
static int localTrack(Str path){
 if(!playable(path)||len(path)>=MAX_PATH_CHARS)return -1;
 for(int i=0;i<st.count;i++)if(!isOnline(i)&&same(lib[i].path,path))return i;
 if(st.count==MAX_LIB)return -1;
 int i=st.count++;Track *t=&lib[i];zero(t,sizeof *t);put(t->path,path);
 Song *s=&t->song;Str base=nameOf(path),dot=extOf(base);
 str(s->title,base,min((int)(dot-base)+1,LEN(s->title)));
 for(int j=1;s->title[j];j++){
  if(prefix(s->title+j,L" - ")&&s->title[j+3]){
   s->title[j]=0;put(s->artist,s->title);
   str(s->title,s->title+j+3,LEN(s->title));break;
  }
 }
 if(!*s->title)put(s->title,base);
 if(!*s->artist)put(s->artist,L"本地音乐");
 if(base>path){
  Str folder=base-1;while(folder>path&&folder[-1]!='\\'&&folder[-1]!='/')folder--;
  str(s->album,folder,min((int)(base-folder),LEN(s->album)));
 }
 dirty=1;return i;
}
static int imported[MAX_QUEUE],importCount;
static void appendLocal(Str path){
 if(importCount>=MAX_QUEUE)return;
 int i=localTrack(path);if(i<0)return;
 for(int j=0;j<importCount;j++)if(imported[j]==i)return;
 imported[importCount++]=i;
}
static void scan(Str folder,int depth){
 if(depth>16||importCount>=MAX_QUEUE||len(folder)>MAX_PATH_CHARS-4)return;
 typedef struct {Find item;W path[MAX_PATH_CHARS];} Folder;
 Folder *d=alloc(sizeof *d);if(!d)return;
 put(d->path,folder);cat(d->path,L"\\*");
 H search=FindFirstFileW(d->path,&d->item);
 if(search!=BAD){
  do{
   Find *f=&d->item;if(f->name[0]=='.'||(f->attr&(0x400|2|4)))continue;
   put(d->path,folder);cat(d->path,L"\\");
   if(!cat(d->path,f->name))continue;
   if(f->attr&16)scan(d->path,depth+1);else appendLocal(d->path);
  }while(importCount<MAX_QUEUE&&FindNextFileW(search,&d->item));
  FindClose(search);
 }
 dispose(d);
}
static void localLyrics(Str path){
 W file[MAX_PATH_CHARS+8];put(file,path);file[extOf(file)-file]=0;cat(file,L".lrc");
 char *raw=alloc(262144);if(!raw)return;
 U n=readBytes(file,raw,262144);if(n){
  W *s=alloc((n+1)*2);
  if(s){decode(raw,n,s,n+1);lineCount=parseLyrics(s,lines);dispose(s);}
 }
 dispose(raw);
}

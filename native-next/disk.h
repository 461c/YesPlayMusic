// A completed, validated download is published with a single rename. No URL
// or account header is ever written to disk. Never evict user-selected files.
static int extension(Str name){
 Str e=extOf(name);
 return eq(e,L".mp3")||eq(e,L".flac")||eq(e,L".m4a")||eq(e,L".wav");
}
static int cachePath(Str id,W *path,int cap,Str ext){
 if(!*cacheDir||!digits(id)||len(id)>22)return 0;
 str(path,cacheDir,cap);return add(path,cap,L"\\")&&add(path,cap,id)&&add(path,cap,ext);
}
static int cachedFile(Str id,W *path,int cap){
 Str ext[]={L".flac",L".mp3",L".m4a",L".wav"};
 for(int i=0;i<4;i++)if(cachePath(id,path,cap,ext[i]) && GetFileAttributesW(path)!=~0u)return 1;
 *path=0;return 0;
}
static int cached(Str id){W p[480];return cachedFile(id,p,LEN(p));}
static int cacheName(Str s){
 if(!number(*s))return 0;
 while(number(*s))s++;
 return *s=='.'&&extension(s)&&extOf(s)==s;
}
static Q cacheBytes(void){
 W pattern[460];put(pattern,cacheDir);cat(pattern,L"\\*");
 Find f;H h=FindFirstFileW(pattern,&f);if(h==BAD)return 0;
 Q bytes=0;
 do{if(!(f.attr&(16|0x400))&&cacheName(f.name))
  bytes+=((Q)f.info[6]<<32)|f.info[7];
 }while(FindNextFileW(h,&f));
 FindClose(h);return bytes;
}
static Str audioExt(Byte *b,U n){
 if(n<12)return 0;
 if(isTag(b,"ID3")||(b[0]==255&&(b[1]&224)==224))return L".mp3";
 if(isTag(b,"fLaC"))return L".flac";
 if(isTag(b,"RIFF")&&isTag(b+8,"WAVE"))return L".wav";
 if(isTag(b+4,"ftyp"))return L".m4a";
 return 0;
}
typedef struct {W temp[480],dest[480],host[160];Byte buffer[65536];} DiskBuffer;
static int downloadFile(Str id,Str url,U expected,int limit,int *cancel){
 DiskBuffer *d=alloc(sizeof *d);if(!d)return 0;
 Str path=0,ext=0;H sessionHttp=0,con=0,r=0,file=BAD;
 int ok=0;U code=0,length=0,size=4,got=0,total=0;
 if(!mediaURL(url,d->host,LEN(d->host),&path)||!cachePath(id,d->temp,LEN(d->temp),L".part"))goto done;
 sessionHttp=WinHttpOpen(L"YesPlayMusicNext/0.3",0,0,0,0);
 if(!sessionHttp)goto done;
 WinHttpSetTimeouts(sessionHttp,4000,6000,10000,12000);
 con=WinHttpConnect(sessionHttp,d->host,443,0);if(!con)goto done;
 r=WinHttpOpenRequest(con,L"GET",path,0,L"https://music.163.com/",0,0x800000);if(!r)goto done;
 U disabled=7;WinHttpSetOption(r,63,&disabled,4);
 if(!WinHttpSendRequest(r,0,0,0,0,0,0)||!WinHttpReceiveResponse(r,0)||
    !WinHttpQueryHeaders(r,0x20000013,0,&code,&size,0)||code!=200)goto done;
 size=4;WinHttpQueryHeaders(r,0x20000005,0,&length,&size,0);
 if((expected&&length&&length!=expected)||(!expected&&!length))goto done;
 if(!expected)expected=length;
 if(expected>512u*1024*1024||expected<1024)goto done;
 if(cacheBytes()+expected>((Q)limit<<20)){ok=-1;goto done;}
 file=CreateFileW(d->temp,0x40000000,0,0,2,0x80,0);if(file==BAD)goto done;
 while(!__atomic_load_n(cancel,__ATOMIC_ACQUIRE)){
  if(!WinHttpReadData(r,d->buffer,sizeof d->buffer,&got))goto done;
  if(!got)break;
  if(!total){ext=audioExt(d->buffer,got);if(!ext)goto done;}
  if(got>expected-total||!writeAll(file,d->buffer,got))goto done;
  total+=got;
 }
 if(total!=expected||!ext||__atomic_load_n(cancel,__ATOMIC_ACQUIRE))goto done;
 CloseHandle(file);file=BAD;
 if(!cachePath(id,d->dest,LEN(d->dest),ext))goto done;
 ok=MoveFileExW(d->temp,d->dest,8);
done:
 if(file!=BAD)CloseHandle(file);
 if(!ok && *d->temp)DeleteFileW(d->temp);
 if(r)WinHttpCloseHandle(r);
 if(con)WinHttpCloseHandle(con);
 if(sessionHttp)WinHttpCloseHandle(sessionHttp);
 dispose(d);return ok;
}

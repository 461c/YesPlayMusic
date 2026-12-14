// Queue exchange is explicit. Only drive-qualified local paths or numeric
// NetEase IDs are imported. Do not open arbitrary stream/file URIs.
static int playlistLine(H f,Str text,char *buf){
 int n=WideCharToMultiByte(65001,0,text,len(text),buf,4092,0,0);
 return n>0&&writeAll(f,buf,n)&&writeAll(f,"\r\n",2);
}
static void portable(int save){
 if(save&&!st.qlen){toast(L"队列为空");return;}
 Open o={0};o.size=sizeof o;o.owner=window;o.file=browseFile;o.maxFile=LEN(browseFile);
 o.filter=L"UTF-8 播放列表\0*.m3u8\0\0";o.defext=L"m3u8";o.flags=0x80000|8|4|(save?2:0x1000);
 *browseFile=0;
 if(save){
  put(browseFile,L"YesPlayMusic.m3u8");if(!GetSaveFileNameW(&o))return;
  if(!same(extOf(browseFile),L".m3u8")){toast(L"请选择 .m3u8 文件");return;}
  char *buf=alloc(4096);if(!buf)return;
  H f=CreateFileW(browseFile,0x40000000,0,0,2,0x80,0);
  int ok=f!=BAD&&playlistLine(f,L"#EXTM3U",buf);
  for(int i=0;ok&&i<st.qlen;i++){
   Track *t=&lib[queue[i]];
   wsprintfW(label,L"#EXTINF:%d,%s - %s",t->song.seconds,t->song.artist,t->song.title);
   for(W *a=label;*a;a++)if(*a<32)*a=' ';
   ok=playlistLine(f,label,buf);
   if(*t->song.id)wsprintfW(label,L"https://music.163.com/#/song?id=%s",t->song.id);
   if(ok)ok=playlistLine(f,*t->song.id?label:t->path,buf);
  }
  if(f!=BAD)CloseHandle(f);
  dispose(buf);toast(ok?L"队列已导出为 M3U8":L"未能完整导出");return;
 }
 if(!GetOpenFileNameW(&o))return;
 U maxBytes=8*1024*1024;char *raw=alloc(maxBytes);if(!raw)return;
 U n=readBytes(browseFile,raw,maxBytes);
 if(!n||n==maxBytes){dispose(raw);toast(L"列表为空或超过 8 MiB");return;}
 W *s=alloc((n+1)*2);if(!s){dispose(raw);return;}
 decode(raw,n,s,n+1);dispose(raw);importCount=0;Str caption=0;
 for(W *p=s;*p&&importCount<MAX_QUEUE;){
  W *line=p;while(*p&&*p!='\r'&&*p!='\n')p++;
  if(*p)*p++=0;
  if(!*line)continue;
  if(prefix(line,L"#EXTINF:")){
   while(*line&&*line!=',')line++;
   caption=*line?line+1:0;continue;
  }
  Str base=L"https://music.163.com/#/song?id=";
  if(prefix(line,base)&&digits(line+len(base))&&len(line+len(base))<23){
   Str id=line+len(base);int k=findID(id);
   if(k<0){
    Song song={0};put(song.id,id);put(song.title,caption&&*caption?caption:id);put(song.artist,L"网易云音乐");k=remember(&song);
   }
   if(k>=0)imported[importCount++]=k;
  }else if(((line[0]|32)>='a'&&(line[0]|32)<='z')&&line[1]==':'&&line[2]=='\\'&&GetFileAttributesW(line)!=~0u)appendLocal(line);
  caption=0;
 }
 dispose(s);finishImport();
}

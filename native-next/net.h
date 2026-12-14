// UTF-16 JSON readers. Views point into one bounded response owned by the job.
static Str ws(Str p){while(p && *p && *p<=32)p++;return p;}
static Str quoted(Str p){
 if(!p || *p!='"')return 0;
 for(p++;*p;p++){
  if(*p=='"')return p+1;
  if(*p=='\\'){if(!p[1])return 0;p++;}
 }
 return 0;
}
static Str skip(Str p){
 p=ws(p);if(!p||!*p)return 0;
 int n=0;
 if(*p=='"')return quoted(p);
 if(*p!='['&&*p!='{'){
  Str a=p;while(*p>32&&*p!=','&&*p!=']'&&*p!='}')p++;
  return a==p?0:p;
 }
 do{
  if(*p=='"'){p=quoted(p);if(!p)return 0;continue;}
  if(*p=='['||*p=='{')n++;
  if(*p==']'||*p=='}')n--;
  p++;
 }while(*p && n>0);
 return n?0:p;
}
static Str field(Str obj,Str key){
 Str p=ws(obj);if(!p||*p!='{')return 0;
 int n=len(key);
 for(p=ws(p+1);p && *p=='"';){
  Str q=quoted(p);if(!q)return 0;
  Str v=ws(q);if(*v!=':')return 0;v=ws(v+1);
  if(q-p==n+2&&prefix(p+1,key))return v;
  p=ws(skip(v));if(!p||*p!=',')return 0;p=ws(p+1);
 }
 return 0;
}
static Str first(Str a){return a && *a=='['?ws(a+1):0;}
static int hex(W c){return number(c)?c-'0':(c|32)>='a'&&(c|32)<='f'?(c|32)-'a'+10:-1;}
static void getString(Str p,W *out,int cap){
 int n=0;out[0]=0;if(!p)return;
 if(*p=='"'){
  p++;
  while(*p && *p!='"' && n<cap-1){
   W v=*p++;
   if(v=='\\'){
    if(!*p)return;
    v=*p++;
    if(v=='u'){
     v=0;for(int k=0;k<4;k++){int h=hex(*p++);if(h<0)return;v=v*16+h;}
    }else if(v=='n')v='\n';else if(v=='r')v='\r';else if(v=='t')v='\t';
   }
   out[n++]=v;
  }
 }else while(number(*p)&&n<cap-1)out[n++]=*p++;
 out[n]=0;
}
#define prop(p,k,out) getString(field(p,L##k),out,LEN(out))
static int asInt(Str p){
 if(!p)return 0;
 int x=0;while(number(*p)&&x<100000000)x=x*10+(*p++-'0');return x;
}
static int songsFrom(Str json,Song *songs){
 Str list=field(field(json,L"result"),L"songs");
 if(!list)list=field(field(json,L"playlist"),L"tracks");
 if(!list)list=field(field(json,L"result"),L"tracks");
 if(!list)list=field(json,L"songs");
 if(!list)list=field(json,L"hotSongs");
 if(!list)list=field(field(json,L"album"),L"songs");
 if(!list)list=field(field(json,L"data"),L"dailySongs");
 if(!list)list=field(json,L"weekData");
 if(!list)list=field(json,L"data");
 int count=0;
 for(Str p=first(list);p && *p=='{' && count<MAX_RESULTS;){
  Song *s=&songs[count];zero(s,sizeof *s);
  Str row=p,inner=field(p,L"simpleSong");
  if(!inner)inner=field(p,L"song");
  if(!inner)inner=field(p,L"songInfo");
  if(inner&&*inner=='{')p=inner;
  prop(p,"id",s->id);prop(p,"name",s->title);
  if(!*s->id)prop(row,"songId",s->id);
  if(!*s->title)prop(row,"songName",s->title);
  Str artists=field(p,L"ar");if(!artists)artists=field(p,L"artists");
  Str album=field(p,L"al");if(!album)album=field(p,L"album");
  prop(first(artists),"name",s->artist);prop(album,"name",s->album);prop(album,"picUrl",s->art);
  s->seconds=asInt(field(p,L"dt"))/1000;
  if(!s->seconds)s->seconds=asInt(field(p,L"duration"))/1000;
  if(digits(s->id)&&s->title[0])count++;
  p=ws(skip(row));if(!p||*p!=',')break;p=ws(p+1);
 }
 return count;
}
// Only send media requests to NetEase-owned HTTPS hosts; never relay user credentials.
static int mediaURL(Str url,W *host,int cap,Str *path){
 if(!url)return 0;
 if(prefix(url,L"https://"))url+=8;else if(prefix(url,L"http://"))url+=7;else return 0;
 int n=0;
 while(*url && *url!='/'){
  W c=*url++;
  if(n>=cap-1||(!number(c)&&!(c>='a'&&c<='z')&&c!='.'&&c!='-'))return 0;
  host[n++]=c;
 }
 host[n]=0;
 if(*url!='/'||n<9)return 0;
 *path=url;
 return (n>8 && eq(host+n-8,L".126.net"))||(n>8 && eq(host+n-8,L".163.com"));
}
static int encodeQuery(Str q,W *out,int cap){
 char data[640];int n=WideCharToMultiByte(65001,0,q,len(q),data,sizeof data,0,0);
 if(n<=0||3*n>=cap)return 0;
 Str hexs=L"0123456789ABCDEF";
 for(int i=0;i<n;i++){
  Byte c=(Byte)data[i];*out++='%';*out++=hexs[c>>4];*out++=hexs[c&15];
 }
 *out=0;return 1;
}
static W prefsFile[420],baseDir[400];
#include "runtime.h"
static U request(Str host,int port,Str path,Byte *bytes,U cap,Str cookie,int post){
#ifdef WITH_RUNTIME
 if(managed&&port!=443){
  if(!eq(host,L"127.0.0.1"))return 0;
  if(apiStarting())WaitForSingleObject(starter,12000);
  port=livePort();if(!port)return 0;
 }
#endif
 H session=WinHttpOpen(L"YesPlayMusicNext/0.2",port==443?0:1,0,0,0);
 if(!session)return 0;
 WinHttpSetTimeouts(session,3500,4500,5000,7000);
 H connect=WinHttpConnect(session,host,(W)port,0);
 H req=connect?WinHttpOpenRequest(connect,post?L"POST":L"GET",path,0,L"https://music.163.com/",0,port==443?0x800000:0):0;
 U total=0,status=0,size=4;
 if(req){
  U disabled=1|2|4; // No redirects, cookies or integrated authentication.
  if(port==443 || !eq(host,L"127.0.0.1") || !cookie || !*cookie)cookie=0;
  if(
#ifdef WITH_RUNTIME
     (!managed||port==443||(livePort()==port&&WinHttpAddRequestHeaders(req,apiHeader,len(apiHeader),0x20000000)))&&
#endif
     WinHttpSetOption(req,63,&disabled,4)&&WinHttpSendRequest(req,cookie,len(cookie),0,0,0,0)&&WinHttpReceiveResponse(req,0)&&
     WinHttpQueryHeaders(req,0x20000013,0,&status,&size,0)&&status==200){
   while(total<cap){
    U n=0;if(!WinHttpReadData(req,bytes+total,cap-total,&n)){total=0;break;}
    if(!n)break;
    total+=n;
   }
  }
  WinHttpCloseHandle(req);
 }
 if(connect)WinHttpCloseHandle(connect);
 WinHttpCloseHandle(session);return total==cap?0:total;
}
// The optional loopback API may be run independently from the Electron app.
static int apiPort=10754;
static W apiIP[24];
static int ipv4(Str s){
 for(int i=0;i<4;i++){
  if(!number(*s))return 0;
  int n=0,k=0;
  while(number(*s)&&k<3){n=n*10+(*s++-'0');k++;}
  if(n>255 || (i<3 && *s++!='.'))return 0;
 }
 return !*s;
}
#include "session.h"
static void loadAPI(Str dir){
 loadPrefs(dir);
 W path[420],port[16];put(path,dir);cat(path,L"\\settings.ini");
 GetPrivateProfileStringW(L"api",L"port",L"10754",port,LEN(port),path);
 int n=asInt(port);if(digits(port)&&n>=1024&&n<=65535)apiPort=n;
 GetPrivateProfileStringW(L"api",L"realIP",L"",apiIP,LEN(apiIP),path);
 if(!ipv4(apiIP))*apiIP=0;
}
#include "disk.h"
typedef struct {
 int kind,local,n,slot,ready,attempt,quality,limit,cancel,code,translated,offset;
 W cookie[SESSION_LEN],other[32];
 U token;
 W query[512],path[3200],encoded[2048],host[160],url[2048];
 H payload;
} Job;
#include "catalog.h"
static void releaseJob(Job *j){if(j){dispose(j->payload);wipe(j,sizeof *j);dispose(j);}}
static void resolve(Job *j){
 int local=j->local;
 W *p=j->path;Str id=j->query;
 if(j->kind==COVER){
  Str img=0;if(!mediaURL(id,j->host,LEN(j->host),&img))return;
  put(j->path,img);if(!contains(j->path,L"?"))cat(j->path,L"?param=480y480");
  j->payload=alloc(ARRAY_LIMIT);
  if(j->payload)j->n=request(j->host,443,p,j->payload,ARRAY_LIMIT,0,0);
  return;
 }
 if(searchType(j->kind)){
  if(!encodeQuery(id,j->encoded,LEN(j->encoded)))return;
  int type=searchType(j->kind);
  Str base=local?(j->attempt?L"/search":L"/cloudsearch"):(j->attempt?L"/api/search/get":L"/api/search/get/web");
  wsprintfW(p,L"%s?type=%d&limit=60&offset=%d&%s=",base,type,j->offset,local?L"keywords":L"s");
  cat(j->path,j->encoded);
 }else if(j->kind>COVER){
  if(!extraPath(j))return;
 }else{
  if(!digits(id)||len(id)>22)return;
  switch(j->kind){
  case LIST:
   if(local&&!j->attempt)wsprintfW(p,L"/playlist/track/all?id=%s&limit=300&offset=%d",id,j->offset);
   else wsprintfW(p,local?L"/playlist/detail?id=%s":L"/api/playlist/detail?id=%s&n=300",id);
   break;
  case SONG:wsprintfW(p,local?L"/song/detail?ids=%s":L"/api/song/detail?ids=[%s]",id);break;
  case STREAM:
   if(local&&!j->attempt)wsprintfW(p,L"/song/url/v1?id=%s&level=%s",id,levels[j->quality]);
   else wsprintfW(p,local?L"/song/url?id=%s&br=%d":L"/api/song/enhance/player/url?ids=[%s]&br=%d",id,j->quality>=3?999000:j->quality==2?320000:j->quality?192000:128000);
   break;
  case LYRIC:wsprintfW(p,local?L"/lyric?id=%s":L"/api/song/lyric?id=%s&lv=-1&kv=-1&tv=-1",id);break;
  default:return;
  }
 }
 if(local && *apiIP){
  cat(j->path,L"&realIP=");cat(j->path,apiIP);
 }
 if(local){
  W stamp[48];wsprintfW(stamp,L"&timestamp=%u",GetTickCount());cat(j->path,stamp);
 }
 U cap=(j->kind==LIST||j->kind==CLOUD||j->kind==BY_USER)?4*ARRAY_LIMIT:ARRAY_LIMIT;
 Byte *raw=alloc(cap);if(!raw)return;
 U n=request(local?L"127.0.0.1":L"music.163.com",local?apiPort:443,p,raw,cap,j->cookie,j->kind>=LIKE&&j->kind!=MV_URL);
 if(!n){dispose(raw);return;}
 W *json=alloc((n+1)*2);
 if(!json){wipe(raw,n);dispose(raw);return;}
 decode((char*)raw,n,json,n+1);wipe(raw,n);dispose(raw);
 if(j->kind==MV_URL){
  prop(field(json,L"data"),"url",j->url);
  Str videoPath=0;
  if(!mediaURL(j->url,j->host,LEN(j->host),&videoPath))*j->url=0;
  if(prefix(j->url,L"http://")){
   int k=len(j->url);
   if(k<LEN(j->url)-1){for(int i=k;i>=4;i--)j->url[i+1]=j->url[i];j->url[4]='s';}
   else *j->url=0;
  }
 }else if((j->kind>=QKEY&&j->kind<=PROFILE)||j->kind>=LIKE){
  authResult(j,json);wipe(json,(n+1)*2);
 }else if(j->kind==DOWNLOAD){
  Str data=field(json,L"data");if(data&&*data=='[')data=first(data);
  prop(data,"url",j->url);
  Str trial=field(data,L"freeTrialInfo");
  if(*j->url&&(!trial||prefix(trial,L"null")))
   j->n=downloadFile(id,j->url,asInt(field(data,L"size")),j->limit,&j->cancel);
 }else if(j->kind==STREAM){
  Str data=first(field(json,L"data"));prop(data,"url",j->url);
  Str path=0;
  if(mediaURL(j->url,j->host,LEN(j->host),&path)){
   if(prefix(j->url,L"http://")){
    int k=len(j->url);if(k>=LEN(j->url)-1){dispose(json);return;}
    for(int i=k;i>=4;i--)j->url[i+1]=j->url[i];
    j->url[4]='s';
   }
   j->n=1;
  }
 }else if(j->kind==LYRIC){
  W *s=alloc((n+1)*2);j->payload=alloc(2*MAX_LRC*sizeof(Line));
  if(s && j->payload){
   getString(field(field(json,L"lrc"),L"lyric"),s,n+1);
   j->n=parseLyrics(s,j->payload);
   getString(field(field(json,L"tlyric"),L"lyric"),s,n+1);
   j->translated=parseLyrics(s,(Line*)j->payload+MAX_LRC);
  }
  dispose(s);
 }else{
  j->payload=alloc(MAX_RESULTS*sizeof(Song));
  if(j->payload)j->n=collection(j->kind)?readCollection(json,j->kind,j->payload):songsFrom(json,j->payload);
 }
 dispose(json);
}
static U worker(H arg){
 Job *j=arg;resolve(j);
 if(!j->n && (searchType(j->kind) || (j->local&&(j->kind==STREAM||(j->kind==LIST&&!j->offset))))){
  dispose(j->payload);j->payload=0;j->attempt=1;resolve(j);
 }
 int slot=j->slot;
 __atomic_store_n(&j->ready,1,__ATOMIC_RELEASE);
 PostMessageW(window,0x8002,slot,0);
 return 0;
}

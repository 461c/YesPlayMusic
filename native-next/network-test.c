// Network integration tests using in-memory WinHTTP, filesystem and QR fixtures.
// Never contacts a live account or server.
#include <stddef.h>
#include <assert.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "main.c"
static int local,sessionSent,writeMode,connections,filesPublished,abortAt;
static U pos,bytesWritten,audioLength=160000;
static W endpoint[3600];
static const char *body;
int PostMessageW(H h,U m,Q w,L l){return 1;}
H GetProcessHeap(void){return (H)1;}
H HeapAlloc(H h,U u,Q n){return calloc(1,n);}
int HeapFree(H h,U u,H p){free(p);return 1;}
int MultiByteToWideChar(U cp,U flags,const char *b,int n,W *out,int cap){
 if(n>cap)return 0;
 for(int i=0;i<n;i++)out[i]=(Byte)b[i];return n;
}
int WideCharToMultiByte(U cp,U flags,Str q,int n,char *out,int cap,H a,H b){
 if(n>cap)return 0;
 for(int i=0;i<n;i++)out[i]=q[i];return n;
}
int CryptStringToBinaryW(Str s,U n,U flags,Byte *bytes,U *size,U *a,U *b){
 assert(eq(s,L"ZmFrZQ=="));*size=4;memcpy(bytes,"fake",4);return 1;
}
U GetTickCount(void){return 101;}
int FindStringOrdinal(U f,Str s,int n,Str q,int count,int ignore){for(int i=0;s[i];i++)if(prefix(s+i,q))return i;return -1;}
int wsprintfW(W *dst,Str fmt,...){
 va_list ap;va_start(ap,fmt);char b[64];W *start=dst;
 while(*fmt){
  if(*fmt=='%'){
   fmt++;if(*fmt=='s'){Str s=va_arg(ap,Str);while(*s)*dst++=*s++;}
   else{assert(*fmt=='d'||*fmt=='u');sprintf(b,"%u",va_arg(ap,U));for(char *z=b;*z;z++)*dst++=*z;}
   fmt++;
  }else *dst++=*fmt++;
 }*dst=0;va_end(ap);return dst-start;
}
H WinHttpOpen(Str a,U b,Str c,Str d,U e){connections++;return (H)1;}
H WinHttpConnect(H s,Str host,W port,U a){
 local=port!=443;
 if(local)assert(eq(host,L"127.0.0.1"));
 else assert(eq(host,L"music.163.com")||eq(host,L"m1.music.126.net"));
 return (H)2;
}
H WinHttpOpenRequest(H c,Str method,Str path,Str v,Str r,H a,U flags){
 put(endpoint,path);assert(!contains(path,L"MUSIC_U"));assert(!local==!!flags);
 writeMode=eq(method,L"POST");pos=0;return (H)3;
}
int WinHttpSetOption(H r,U o,H v,U n){assert(o==63&&(*(U*)v&2));return 1;}
int WinHttpSetTimeouts(H s,int a,int b,int c,int d){return 1;}
int WinHttpSendRequest(H r,Str hdr,U sz,H p,U n,U m,Q val){
 sessionSent=!!hdr;
 if(hdr)assert(local&&validHeader(hdr));
 return 1;
}
int WinHttpReceiveResponse(H r,H v){return 1;}
int WinHttpQueryHeaders(H r,U flags,Str name,H value,U *size,U *idx){
 *(U*)value=flags==0x20000013?200:audioLength;return 1;
}
int WinHttpReadData(H r,H data,U cap,U *n){
 if(eq(endpoint,L"/song.mp3")){
  assert(!sessionSent);
  if(abortAt&&pos>=(U)abortAt)return 0;
  *n=min(cap,audioLength-pos);memset(data,1,*n);
  if(!pos)memcpy(data,"ID3",3);pos+=*n;return 1;
 }
 U size=strlen(body);*n=min(cap,size-pos);memcpy(data,body+pos,*n);pos+=*n;return 1;
}
int WinHttpCloseHandle(H h){return 1;}
H FindFirstFileW(Str path,Find *f){return BAD;}
int FindNextFileW(H h,Find *f){return 0;}
int FindClose(H h){return 1;}
H CreateFileW(Str p,U a,U b,H c,U d,U e,H f){assert(eq(p,L"cache\\55.part"));bytesWritten=0;return (H)1;}
int CloseHandle(H h){return 1;}
int WriteFile(H f,const void *data,U n,U *written,H overlapped){
 assert(n<=65536);bytesWritten+=n;*written=n;return 1;
}
int DeleteFileW(Str p){assert(eq(p,L"cache\\55.part"));return 1;}
int MoveFileExW(Str part,Str dest,U flags){
 assert(eq(dest,L"cache\\55.mp3")&&bytesWritten==audioLength);filesPublished++;return 1;
}
static Job *mock(int kind,Str q,const char *fixture,int isLocal){
 body=fixture;Job *j=alloc(sizeof(Job));j->kind=kind;j->local=isLocal;j->limit=2048;j->quality=3;put(j->query,q);
 if(kind!=QCHECK)put(j->cookie,L"Cookie: MUSIC_U=synthetic");
 resolve(j);return j;
}
int main(void){
 _Static_assert(sizeof(Credential)==80&&offsetof(Methods,updateVideo)==32*8,"Win64 layout");
 put(cacheDir,L"cache");
 Job *j=mock(QKEY,L"","{\"data\":{\"unikey\":\"demo\"}}",1);
 assert(j->n&&eq(j->url,L"demo"));releaseJob(j);
 j=mock(QIMAGE,L"abc","{\"data\":{\"qrimg\":\"data:image/png;base64,ZmFrZQ==\"}}",1);
 assert(j->n==4);releaseJob(j);
 j=mock(QCHECK,L"demo","{\"code\":803,\"cookie\":\"MUSIC_U=synthetic; Path=/; HttpOnly;;__csrf=example; Path=/\"}",1);
 assert(j->n&&eq(j->url,L"Cookie: MUSIC_U=synthetic; __csrf=example"));releaseJob(j);
 j=mock(QCHECK,L"demo","{\"code\":803,\"cookie\":\"MUSIC_U=abc\\r\\nInjected\"}",1);
 assert(!j->n);releaseJob(j);
 j=mock(PROFILE,L"","{\"profile\":{\"nickname\":\"Test\",\"userId\":1234}}",1);
 assert(j->n&&eq(j->other,L"1234")&&sessionSent);releaseJob(j);
 j=mock(STREAM,L"1","{\"data\":[{\"url\":\"http://m1.music.126.net/song.mp3\"}]}",1);
 assert(j->n&&eq(j->url,L"https://m1.music.126.net/song.mp3")&&contains(endpoint,L"lossless"));releaseJob(j);
 j=mock(SEARCH,L"abc","{\"result\":{\"songs\":[{\"name\":\"one\",\"id\":1}]}}",0);
 assert(!sessionSent&&j->n==1&&!writeMode);releaseJob(j);
 j=mock(DAILY,L"","{\"data\":{\"dailySongs\":[{\"name\":\"one\",\"id\":1}]}}",1);
 assert(j->n==1);releaseJob(j);
 j=mock(CLOUD,L"","{\"data\":[{\"simpleSong\":{\"id\":1,\"name\":\"one\"}},{\"simpleSong\":{\"id\":2,\"name\":\"two\"}}]}",1);
 assert(j->n==2);releaseJob(j);
 j=mock(BY_USER,L"12","{\"playlist\":[{\"name\":\"music\",\"id\":42,\"trackCount\":10}]}",1);
 assert(j->n==1&&eq(((Song*)j->payload)->id,L"42"));releaseJob(j);
 j=mock(LYRIC,L"9","{\"lrc\":{\"lyric\":\"[00:02.00]word\"},\"tlyric\":{\"lyric\":\"[00:02.00]translation\"}}",1);
 assert(j->n&&j->translated);releaseJob(j);
 j=mock(LIKE,L"123","{\"code\":200}",1);assert(j->n&&sessionSent&&writeMode);releaseJob(j);
 const char *item="{\"data\":{\"size\":160000,\"url\":\"https://m1.music.126.net/song.mp3\"}}";
 j=mock(DOWNLOAD,L"55",item,1);assert(j->n==1&&filesPublished==1);releaseJob(j);
 abortAt=60000;j=mock(DOWNLOAD,L"55",item,1);assert(!j->n&&filesPublished==1);releaseJob(j);
 audioLength=170000;j=mock(DOWNLOAD,L"55",item,1);assert(!j->n&&filesPublished==1);releaseJob(j);
 j=mock(DOWNLOAD,L"55","{\"data\":{\"url\":\"https://m1.music.126.net/song.mp3\",\"freeTrialInfo\":{}}}",1);
 assert(!j->n&&sessionSent&&filesPublished==1);releaseJob(j);
 puts("OK: simulated QR, session isolation, search, daily, cloud, playlists, translation, quality, mutation and offline integrity.");
}

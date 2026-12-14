// Headless native regression suite. Platform I/O, rendering and MFPlay are mocked.
#include <assert.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "main.c"
_Static_assert(offsetof(Methods,volume)==20*8 && offsetof(Methods,shutdown)==38*8,"MFPlay layout");
_Static_assert(sizeof(Find)==592 && sizeof(Tray)==976 && sizeof(Msg)==48,"Win64 ABI");
static int state,stops,volumeCalls,ends;
static L last;
static int fakeState(H p,int *s){*s=state;return 0;}
static int fakeDuration(H p,const Guid *g,Value *v){v->ticks=900000000;return 0;}
static int fakePosition(H p,const Guid *g,Value *v){v->ticks=120000000;return 0;}
static int fakeSeek(H p,const Guid *g,Value *v){assert(v->vt==20);last=v->ticks;return 0;}
static int fakeVolume(H p,float vol){assert(vol>=0 && vol<=1);volumeCalls++;return 0;}
static int shutdown(H p){stops++;return 0;}
static Methods ops={.release=release,.seek=fakeSeek,.state=fakeState,.duration=fakeDuration,
 .position=fakePosition,.volume=fakeVolume,.shutdown=shutdown};
static Methods *methods=&ops;
static int create(Str path,int play,U flags,H cb,H win,Player *out){
 assert(play && cb==&sink && path[0]);*out=&methods;state=2;return 0;
}
int PostMessageW(H h,U msg,Q w,L l){assert(msg==0x8001 && w==generation && l==1);ends++;return 1;}
U GetFileAttributesW(Str path){return ~0u;}
int InvalidateRect(H h,Rect *r,int b){return 1;}
U GetTickCount(void){return 100;}
int CompareStringOrdinal(Str a,int n,Str b,int m,int ignore){return eq(a,b)?2:0;}
int FindStringOrdinal(U f,Str s,int n,Str q,int count,int ignore){for(int i=0;s[i];i++)if(prefix(s+i,q))return i;return -1;}
int MultiByteToWideChar(U cp,U f,const char *p,int size,W *out,int cap){
 if(size>cap)return 0;
 for(int i=0;i<size;i++)out[i]=(Byte)p[i];
 return size;
}
U GetPrivateProfileStringW(Str sec,Str name,Str fallback,W *out,U cap,Str path){str(out,fallback,cap);return len(out);}
static Byte disk[65536];static U off,used;
int SHGetFolderPathW(H a,int b,H c,U d,W *out){str(out,L"test",5);return 0;}
int CreateDirectoryW(Str p,H a){return 1;}
H CreateFileW(Str p,U a,U b,H c,U d,U e,H f){off=0;if(a==0x40000000)used=0;return (H)1;}
int CloseHandle(H h){return 1;}
int ReadFile(H h,H p,U n,U *done,H ov){
 if(n>sizeof disk || off>used || n>used-off)return 0;
 memcpy(p,disk+off,n);off+=n;*done=n;return 1;
}
int WriteFile(H h,const void *p,U n,U *done,H ov){
 assert(off+n<=sizeof disk);memcpy(disk+off,p,n);off+=n;used=off;*done=n;return 1;
}
int MoveFileExW(Str a,Str b,U f){return 1;}
static void audioTest(void){
 createPlayer=create;startAudio(L"one.wav");poll();
 assert(playing && duration==900000000 && elapsed==120000000);
 seek(-1);assert(last==0);seek(duration+1);assert(last==duration-1);
 setVolume(140);assert(volume==100);setVolume(-4);assert(!volume && volumeCalls>=3);
 Event ev={11,0,player,1,0};event(&sink,&ev);assert(ends==1);
 state=3;poll();assert(!playing);startAudio(L"two.wav");assert(stops==1);
 closeAudio();event(&sink,&ev);assert(ends==1 && !player && stops==2);
}
static void parserTest(void){
 assert(ipv4(L"203.0.113.7")&&!ipv4(L"0.0.0.256")&&!ipv4(L"1.2.3.4&x")&&!ipv4(L"1.2.3"));
 Str searchData=L"{\"result\":{\"songs\":[{\"id\":2222222222,\"name\":\"歌\\u66f2\\\"甲\",\"ar\":[{\"name\":\"小王\"}],\"al\":{\"name\":\"专辑\"},\"dt\":123456},{\"name\":\"无效\"},{\"id\":\"7\",\"name\":\"乙\",\"artists\":[{\"name\":\"人\"}],\"album\":{\"name\":\"A\"},\"duration\":63000}]}}";
 assert(songsFrom(searchData,results)==2);
 assert(eq(results[0].id,L"2222222222")&&eq(results[0].title,L"歌曲\"甲")&&eq(results[0].artist,L"小王")&&results[0].seconds==123);
 assert(eq(results[1].album,L"A")&&results[1].seconds==63);
 assert(songsFrom(L"{\"playlist\":{\"tracks\":[{\"name\":\"A\",\"id\":5}]}}",results+2)==1);
 assert(songsFrom(L"{\"result\":{\"tracks\":[{\"name\":\"B\",\"id\":6}]}}",results+3)==1);
 W host[160];Str path;
 assert(mediaURL(L"http://m7.music.126.net/music.mp3",host,LEN(host),&path)&&eq(path,L"/music.mp3"));
 assert(!mediaURL(L"https://music.163.com.example.com/file",host,LEN(host),&path));
 assert(!mediaURL(L"file:///song",host,LEN(host),&path));
 W lyric[200];
 getString(field(field(L"{\"lrc\":{\"lyric\":\"[offset:50]\\n[01:01.20][00:02.004]第二句\\n[00:01.2]第一句\"}}",L"lrc"),L"lyric"),lyric,200);
 int n=parseLyrics(lyric,lines);assert(n==3);
 assert(lines[0].ms==1150&&lines[1].ms==1954&&lines[2].ms==61150);
 assert(lineAt(lines,n,1149)==-1&&lineAt(lines,n,1954)==1&&lineAt(lines,n,70000)==2);
 Song tag={0};
 Byte mp3[]={'I','D','3',3,0,0,0,0,0,14,'T','I','T','2',0,0,0,4,0,0,0,'Y','P','M'};
 id3(mp3,sizeof mp3,&tag);assert(eq(tag.title,L"YPM"));
 Byte flac[44]={'f','L','a','C',134,0,0,36};flac[39]=4;flac[40]=255;
 Picture pic=flacImage(flac,sizeof flac);assert(pic.size==4&&pic.data[0]==255);
 for(int i=0;i<44;i++)assert(!flacImage(flac,i).size);
 for(int i=0;i<24;i++)assert(!id3(mp3,i,&tag).size);
 for(int i=0;i<20000;i++){
  W buf[96];int n=i%95;
  for(int j=0;j<n;j++)buf[j]=L"{[:\\\"u1234,}] "[noise(i*99+j)%13];
  buf[n]=0;getString(buf,lyric,200);songsFrom(buf,results+5);parseLyrics(buf,lines);
 }
}
static void libraryTest(void){
 assert(localTrack(L"C:\\Music\\小王 - 春天.mp3")==0);
 assert(localTrack(L"C:\\Music\\小王 - 春天.mp3")==0);
 assert(st.count==1&&eq(lib[0].song.artist,L"小王")&&eq(lib[0].song.title,L"春天"));
 assert(eq(lib[0].song.album,L"Music"));
 assert(localTrack(L"C:\\Notes.txt")==-1);
 view=RESULTS;resultCount=2;rebuild();buildQueue(1);
 assert(st.count==3&&st.qlen==2&&queue[1]==2&&st.qindex==1);
 view=LIBRARY;put(keyword,L"春");rebuild();assert(viewCount==1&&rowIndex(0)==0);
 like(2);view=FAVORITES;rebuild();assert(viewCount==1&&rowIndex(0)==2);
 view=HISTORY;lib[1].recent=7;lib[0].recent=8;rebuild();assert(viewCount==2&&order[0]==0);
 st.now=2;volume=84;elapsed=180000000;put(stateFile,L"test");saveState();
 assert(used>0);st.count=0;lib[2].liked=0;queue[1]=0;volume=0;loadState();
 assert(st.count==3&&st.now==2&&volume==84&&lib[2].liked&&queue[1]==2&&elapsed==180000000);
 used--;loadState();assert(!stateFile[0]);
}
int main(void){
 audioTest();parserTest();libraryTest();
 puts("OK: MFPlay state, media URLs, both playlist schemas, lyrics, metadata, filters, queue, favorites, state round-trip and truncation.");
 return 0;
}

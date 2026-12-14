// Portable, headless regression checks. The fake backend makes no COM calls.
#include <assert.h>
#include <stddef.h>
#include "main.c"
_Static_assert(offsetof(Methods,volume)==20*8 && offsetof(Methods,shutdown)==38*8,"MFPlay layout");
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
 assert(play && cb==&sink && path==paths[indexNow]);
 *out=&methods;state=2;return 0;
}
int PostMessageW(H h,U msg,Q w,L l){assert(msg==0x8001 && w==generation && l==1);ends++;return 1;}
int InvalidateRect(H h,Rect *r,int b){return 1;}
int main(void){
 createPlayer=create;count=12;
 selectTrack(-1);assert(indexNow==11 && top==6);poll();
 assert(playing && duration==900000000 && elapsed==120000000);
 seek(-1);assert(last==0);seek(duration+1);assert(last==duration-1);
 setVolume(140);assert(volume==100);setVolume(-4);assert(!volume && volumeCalls>=3);
 Event ev={11,0,player,1,0};event(&sink,&ev);assert(ends==1);
 state=3;poll();assert(!playing);
 selectTrack(12);assert(!indexNow && !top && stops==1);
 closeAudio();event(&sink,&ev);assert(ends==1 && !player && stops==2);
 return 0;
}

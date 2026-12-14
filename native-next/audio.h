// Media Foundation MFPlay COM ABI. Calls run on the UI apartment.
// IMFPMediaPlayer methods follow the Windows SDK mfplay.h vtable order.
typedef struct { Q lo,hi; } Guid;
typedef struct { W vt,res[3]; L ticks,pad; } Value;
typedef int (*Op)(H);
typedef int (*TimeOp)(H,const Guid*,Value*);
typedef struct {
 H unknown[2]; U (*release)(H);
 Op play,pause,stop,step;
 TimeOp seek,position,duration;
 H rates[3]; int (*state)(H,int*);
 H items[5]; H getVolume; int (*volume)(H,float);
 H videoInfo[11]; Op updateVideo; H other[5]; Op shutdown;
} Methods;
typedef Methods **Player;
typedef struct { int type,hr; Player source; int state; H properties; } Event;
typedef struct { int (*query)(H,Guid*,H*); U (*retain)(H); U (*release)(H); void (*event)(H,Event*); } Sink;
typedef int (*CreatePlayer)(Str,int,U,H,H,Player*);
static Player player;
static CreatePlayer createPlayer;
static const Guid timeFormat={0,0};
static U generation;
static L elapsed,duration;
static int playing,failed,volume=70;
static int query(H self,Guid *id,H *out){
 if(!out) return (int)0x80004003;
 *out=0;
 if((id->lo==0 && id->hi==0x46000000000000c0ULL) ||
    (id->lo==0x4fea5fdb766c8ffbULL && id->hi==0xbd516f9912b98da2ULL)){
   *out=self; return 0;
 }
 return (int)0x80004002;
}
// Static singleton: its lifetime is the entire process.
static U retain(H self){return 2;}
static U release(H self){return 1;}
static void event(H self,Event *e){
 if(!e || e->source!=player || !player)return;
 if(e->type==11 || e->type==10 || (e->type==6 && e->hr<0))
   PostMessageW(window,0x8001,generation,e->type==11 && e->hr>=0);
}
static Sink callbacks={query,retain,release,event};
static Sink *sink=&callbacks;
static void closeAudio(void){
 Player old=player; player=0; generation++;
 if(old){ (*old)->shutdown(old); (*old)->release(old); }
 elapsed=duration=playing=failed=0;
}
static void setVolume(int percent){
 volume=percent<0?0:percent>100?100:percent;
 if(player)(*player)->volume(player,(float)volume/100.0f);
}
static void startAudio(Str path){
 closeAudio();
 int hr=createPlayer(path,1,0,&sink,0,&player);
 if(hr<0 || !player){ closeAudio(); failed=1; return; }
 setVolume(volume);
 playing=0;
}
static void poll(void){
 if(!player || failed)return;
 Value pos={0},len={0}; int state=0;
 if(!(*player)->state(player,&state)){
   int wasPlaying=playing; playing=state==2;
   if(state==2 && !wasPlaying) setVolume(volume);
 }
 if(!duration && !(*player)->duration(player,&timeFormat,&len) && len.ticks>0)duration=len.ticks;
 if(!(*player)->position(player,&timeFormat,&pos))elapsed=pos.ticks;
}
static void seek(L ticks){
 if(!player || duration<=0)return;
 Value v={20,{0},ticks<0?0:ticks>=duration?duration-1:ticks,0};
 if(!(*player)->seek(player,&timeFormat,&v))elapsed=v.ticks;
}

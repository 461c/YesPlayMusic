// Read only a bounded leading tag for the currently playing local song.
// No catalog-wide tag scan or album-art cache.
typedef struct {const Byte *data;int size;} Picture;
static U big(const Byte *p){return ((U)p[0]<<24)|((U)p[1]<<16)|((U)p[2]<<8)|p[3];}
static U syncSize(const Byte *p){
 if((p[0]|p[1]|p[2]|p[3])&128)return ~0u;
 return (p[0]<<21)|(p[1]<<14)|(p[2]<<7)|p[3];
}
static int isTag(const Byte *p,const char *id){
 for(int i=0;id[i];i++)if(p[i]!=(Byte)id[i])return 0;
 return 1;
}
static void readTextFrame(const Byte *p,int n,W *out,int cap){
 if(n<2||n>8192)return;
 int encoding=*p++,j=0;n--;
 if(encoding==0){for(;j<n&&j<cap-1&&p[j];j++)out[j]=p[j];}
 else if(encoding==3){
  j=MultiByteToWideChar(65001,8,(const char*)p,n,out,cap-1);
 }else if(encoding==1||encoding==2){
  int be=encoding==2;
  if(n>=2&&((p[0]==255&&p[1]==254)||(p[0]==254&&p[1]==255))){
   be=p[0]==254;p+=2;n-=2;
  }
  for(;j<n/2&&j<cap-1;j++)out[j]=be?(p[2*j]<<8|p[2*j+1]):(p[2*j+1]<<8|p[2*j]);
 }
 if(j>0)out[j]=0;
}
static Picture id3(const Byte *b,U n,Song *s){
 Picture art={0};
 if(n<10||!isTag(b,"ID3")||(b[3]!=3&&b[3]!=4)||(b[5]&0xc0))return art;
 U end=syncSize(b+6);if(end>n-10)return art;
 end+=10;
 for(U i=10;i+10<=end;){
  const Byte *head=b+i,*p=head+10;
  U bytes=b[3]==4?syncSize(head+4):big(head+4);
  if(!head[0]||!bytes||bytes>end-i-10)break;
  i+=10+bytes;
  if(head[9])continue;
  if(isTag(head,"TIT2"))readTextFrame(p,bytes,s->title,LEN(s->title));
  if(isTag(head,"TPE1"))readTextFrame(p,bytes,s->artist,LEN(s->artist));
  if(isTag(head,"TALB"))readTextFrame(p,bytes,s->album,LEN(s->album));
  if(isTag(head,"APIC")&&bytes>8){
   U a=1;while(a<bytes&&p[a])a++;
   if(a+2>=bytes)continue;
   int type=p[a+1];a+=2;
   if(p[0]==1||p[0]==2){while(a+1<bytes&&(p[a]||p[a+1]))a+=2;a+=2;}
   else{while(a<bytes&&p[a])a++;a++;}
   if(a<bytes && (!art.size||type==3)){art.data=p+a;art.size=bytes-a;}
  }
 }
 return art;
}
static Picture flacImage(const Byte *p,U n){
 Picture art={0};
 if(n<8||!isTag(p,"fLaC"))return art;
 for(U i=4;i+4<=n;){
  int last=p[i]&128,type=p[i]&127;
  U size=big(p+i)&0xffffff;i+=4;
  if(size>n-i)break;
  if(type==6 && size>=32){
   const Byte *data=p+i;
   U mime=big(data+4);if(mime>size-32)break;
   U desc=big(data+8+mime);if(desc>size-32-mime)break;
   U off=32+mime+desc,bytes=big(data+off-4);
   if(bytes<=size-off){art.data=data+off;art.size=bytes;return art;}
  }
  i+=size;if(last)break;
 }
 return art;
}
static void localArt(Track *track){
 Str file=track->path;
 if(same(extOf(file),L".mp3")||same(extOf(file),L".flac")){
  Byte *raw=alloc(2097152);
  if(raw){
   U n=readBytes(file,raw,2097152);
   Picture pic=id3(raw,n,&track->song);
   if(!pic.size)pic=flacImage(raw,n);
   int ok=pic.size && setImage(pic.data,pic.size);dispose(raw);
   if(ok)return;
  }
 }
 folderArt(file);
}

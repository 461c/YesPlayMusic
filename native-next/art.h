// Original procedurally drawn sleeves. Pixel values here are 0xRRGGBB.
static U mix(U a,U b,int t){
 int k=256-clamp(t,256);t=256-k;
 return ((((a&0xff00ff)*k+(b&0xff00ff)*t)>>8)&0xff00ff)|
        ((((a&0x00ff00)*k+(b&0x00ff00)*t)>>8)&0x00ff00);
}
static const U palettes[6][5]={
 {0x5156ac,0xf0a8ab,0xffe8bc,0x604982,0x172455},
 {0x984446,0xff8060,0xffdf8d,0xc63b3f,0x541c39},
 {0x123f72,0x55c8bf,0xd3fac6,0x188791,0x09283b},
 {0x333da6,0x8c97fd,0xffdfcb,0x4641a8,0x151844},
 {0x913668,0xef83af,0xffe7c6,0xb1447e,0x4b1845},
 {0x21343f,0x98a8ac,0xe8f3e1,0x627886,0x111626}
};
static U noise(U v){v^=v>>16;v*=0x7feb352d;v^=v>>15;v*=0x846ca68b;return v^(v>>16);}
static int ridge(int x,int span,U key){
 U i=x/span;int t=x%span*256/span;t=t*t*(768-2*t)/65536;
 return (((noise(key+i)&255)*(256-t)+(noise(key+i+1)&255)*t)>>8)-128;
}
static void landscape(U *out,int w,int h,int style){
 const U *p=palettes[style%6];
 int sx=style?w*(style%2?63:40)/100:w*76/100,sy=h*(style?41:44)/100,r=h*(style?21:18)/100;
 for(int x=0;x<w;x++){
  int dx=x-sx;if(!style)dx=dx*2/3;
  int edge[5];
  for(int z=0;z<5;z++){
   int key=(style+1)*4321+z*177;
   int shape=ridge(x,h/2,key)+ridge(x,h/6,key+10)/3+ridge(x,h/18,key+3)/8+ridge(x,6,key+1)/22;
   edge[z]=h*(51+z*10)/100+shape*h/1150;
  }
  for(int y=0;y<h;y++){
   int dy=y-sy,dist=dx*dx+dy*dy;
   U c=mix(p[0],p[1],y*360/h);
   int glow=clamp(126-dist*210/(h*h),126);
   c=mix(c,p[2],glow);
   if(dist<r*r)c=mix(0xffffed,p[2],(dy+r)*128/r);
   if(style==5 && y<h/3 && (noise(y*w+x)%550)==0)c=0xffffff;
   for(int z=0;z<5;z++)if(y>=edge[z]){
    c=mix(p[3],p[4],z*64);
    c=mix(c,p[1],max(0,100-z*25)+clamp((y-edge[z])*180/h,40));
   }
   if(!style)c=mix(c,0x141b47,clamp(224-x*315/w,224));
   // Distinct artwork for the different charts: waves, ascending stripes,
   // an orbiting record and an electronic horizon.
   if(style==2){
    c=mix(0x11374c,0x6ccdb8,y);
    for(int i=0;i<8;i++){
     int phase=x-120+i*13;
     int crest=55+i*19+phase/4-(phase*phase)/450+ridge(x,105,i+1)/7;
     if(y>crest)c=mix(0x9cecca,0x033448,i*36);
     if(y==crest)c=0xd3ffdb;
    }
   }else if(style==3){
    int a=(x*3+y*2)/32,off=(x*3+y*2)%32;
    c=mix(0x3128a2,0x89b4ff,clamp(x-y+140,255));
    if(off<15 && y>80+(a%5)*13-x/3)c=mix(0xc8fdff,0x4836d6,clamp(y+off*3,256));
    if(y>140)c=mix(c,0x161756,(y-140)*2);
   }else if(style==4){
    c=mix(0xff93a2,0x972556,y);
    int xx=x-154,yy=y-92,rs=xx*xx+yy*yy;
    if(rs<9400){
     c=mix(0x371734,0xaa4773,clamp(130+xx-yy,215));
     if(rs%670<65)c=mix(c,0xff98bf,70);
     if(rs<1024)c=0xffd5a5;
     if(rs<50)c=0xb83369;
    }
    if(x>45 && y>49 && 2*y-x>100 && 2*y-x<123)c=0xffbd8c;
   }else if(style==5){
    c=mix(0x0a121d,0x415265,y);
    int z=y-134;
    if(z>0){
     if((x*380/(z+30)+1000)%65<4 || 5000/(z+12)%16<2)c=0x98e3cb;
     c=mix(c,0x04111c,z*2);
    }else if(dist<r*r)c=(y%8<2 && y>90)?0x1e3441:0xb8feca;
    else if(noise(y*w+x)%280==0)c=0xffffff;
   }
   int grain=(int)(noise(y*w+x)%14)-7;
   out[y*w+x]=mix(c,grain<0?0:0xffffff,grain<0?-grain:grain);
  }
 }
}
static U hero[1152*256],sleeve[5][240*240];
static H image,imageStream;
static Q gdip;
static void forgetArt(void){
 if(image){GdipDisposeImage(image);image=0;}
 if(imageStream){Methods **stream=imageStream;(*stream)->release(stream);imageStream=0;}
}
static int setImage(const Byte *data,int n){
 if(!gdip||!data||n<=0)return 0;
 if(!((n>3&&data[0]==255&&data[1]==216&&data[2]==255)||
      (n>8&&data[0]==137&&data[1]=='P'&&data[2]=='N'&&data[3]=='G')))return 0;
 forgetArt();
 imageStream=SHCreateMemStream(data,n);
 U w=0,h=0;
 if(!imageStream||GdipLoadImageFromStream(imageStream,&image)||!image||
    GdipGetImageWidth(image,&w)||GdipGetImageHeight(image,&h)||!w||!h||w>4096||h>4096||(Q)w*h>10000000){
  forgetArt();return 0;
 }
 return 1;
}
static void folderArt(Str file){
 W path[MAX_PATH_CHARS+16];put(path,file);
 int n=(int)(nameOf(file)-file);
 Str variants[]={L"cover.jpg",L"folder.jpg",L"cover.png",L"front.jpg"};
 for(int i=0;i<LEN(variants);i++){
  path[n]=0;cat(path,variants[i]);
  if(GetFileAttributesW(path)==~0u)continue;
  Byte *raw=alloc(2097152);if(!raw)return;
  U bytes=readBytes(path,raw,2097152);
  int ok=bytes<2097152 && setImage(raw,bytes);dispose(raw);if(ok)break;
 }
}

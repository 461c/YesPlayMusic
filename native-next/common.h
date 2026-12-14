#define LEN(a) ((int)(sizeof(a)/sizeof(*(a))))
#define BAD ((H)(L)-1)
#define MAX_PATH_CHARS 768
#define MAX_LIB 5000
#define MAX_RESULTS 300
#define MAX_QUEUE 5000
#define MAX_LRC 600
#define ARRAY_LIMIT 1048576
static int clamp(int n,int hi){return n<0?0:n>hi?hi:n;}
static int min(int a,int b){return a<b?a:b;}
static int max(int a,int b){return a>b?a:b;}
static H alloc(Q n){return HeapAlloc(GetProcessHeap(),8,n);}
static void dispose(H p){if(p)HeapFree(GetProcessHeap(),0,p);}
static void zero(H dst,Q n){Byte *d=dst;while(n--)*d++=0;}
static void copy(H dst,const void *src,Q n){Byte *d=dst;const Byte *s=src;while(n--)*d++=*s++;}
static int len(Str s){int n=0;while(s && s[n])n++;return n;}
static void str(W *dst,Str src,int n){
 if(n<=0)return;
 while(src && *src && n-->1)*dst++=*src++;
 *dst=0;
}
#define put(d,s) str(d,s,LEN(d))
static int add(W *dst,int n,Str src){
 int i=len(dst);if(i+len(src)>=n)return 0;
 str(dst+i,src,n-i);return 1;
}
#define cat(d,s) add(d,LEN(d),s)
static int prefix(Str s,Str p){while(*p)if(*s++!=*p++)return 0;return 1;}
static int eq(Str a,Str b){while(*a && *a==*b){a++;b++;}return *a==*b;}
static int same(Str a,Str b){return CompareStringOrdinal(a,-1,b,-1,1)==2;}
static int contains(Str a,Str b){return !*b || (*a && FindStringOrdinal(0x400000,a,-1,b,-1,1)>=0);}
static int number(W c){return c>='0'&&c<='9';}
static int digits(Str s){if(!*s)return 0;while(*s)if(!number(*s++))return 0;return 1;}
static Str nameOf(Str p){Str name=p;while(*p){if(*p=='\\'||*p=='/')name=p+1;p++;}return name;}
static Str extOf(Str p){Str dot=0;p=nameOf(p);while(*p){if(*p=='.')dot=p;p++;}return dot?dot:p;}
static int decode(const char *src,int n,W *out,int cap){
 if(n<=0 || cap<=1)return 0;
 int k=0;
 if(n>=2 && (Byte)src[0]==255 && (Byte)src[1]==254){
  k=min((n-2)/2,cap-1);copy(out,src+2,k*2);
 }else{
  if(n>=3 && (Byte)src[0]==239 && (Byte)src[1]==187 && (Byte)src[2]==191){src+=3;n-=3;}
  k=MultiByteToWideChar(65001,8,src,n,out,cap-1);
  if(!k)k=MultiByteToWideChar(936,0,src,n,out,cap-1);
 }
 out[k]=0;return k;
}
static U readBytes(Str path,H data,U cap){
 H file=CreateFileW(path,0x80000000,7,0,3,0x80,0);U n=0;
 if(file!=BAD){if(!ReadFile(file,data,cap,&n,0))n=0;CloseHandle(file);}
 return n;
}
static int writeAll(H f,const void *p,U size){
 U done=0;return !size || (WriteFile(f,p,size,&done,0)&&done==size);
}
typedef struct {
 W id[24],title[128],artist[100],album[96],art[256];
 int seconds;
} Song;
typedef struct {
 Song song;
 W path[MAX_PATH_CHARS];
 U liked,recent;
} Track;
typedef struct {int ms; W text[200];} Line;
static int parseTime(Str s,int *at){
 int m=0,n=0,f=0,d=0;
 if(*s++!='['||!number(*s))return 0;
 while(number(*s)&&m<1000)m=m*10+(*s++-'0');
 if(*s++!=':'||!number(*s))return 0;
 while(number(*s)&&n<100)n=n*10+(*s++-'0');
 if(*s=='.'||*s==':'){
  s++;
  while(number(*s)){if(d<3)f=f*10+(*s-'0');d++;s++;}
  while(d++<3)f*=10;
 }
 if(*s!=']'||n>=60||m>999)return 0;
 *at=(m*60+n)*1000+f;return 1;
}
static int parseLyrics(W *raw,Line *lines){
 int count=0,offset=0;
 for(W *p=raw;*p&&count<MAX_LRC;){
  W *s=p;while(*p&&*p!='\n'&&*p!='\r')p++;
  if(*p)*p++=0;
  if(prefix(s,L"[offset:")){
   s+=8;int neg=*s=='-';if(neg || *s=='+')s++;
   int v=0;while(number(*s)&&v<60000)v=v*10+(*s++-'0');
   offset=neg?-v:v;continue;
  }
  int times[12],k=0;
  while(k<12 && parseTime(s,&times[k])){
   k++;while(*s && *s!=']')s++;if(*s)s++;
  }
  while(*s==' '||*s=='\t')s++;
  if(!*s)continue;
  for(int i=0;i<k&&count<MAX_LRC;i++){
   int j=count++;
   while(j && lines[j-1].ms>times[i]){copy(&lines[j],&lines[j-1],sizeof(Line));j--;}
   lines[j].ms=times[i];put(lines[j].text,s);
  }
 }
 for(int i=0;i<count;i++)lines[i].ms=max(0,lines[i].ms-offset);
 return count;
}
static int lineAt(Line *lines,int count,int ms){
 int a=0,b=count;while(a<b){int mid=(a+b)/2;if(lines[mid].ms<=ms)a=mid+1;else b=mid;}
 return a-1;
}
static int isTag(const Byte *p,const char *id){
 for(int i=0;id[i];i++)if(p[i]!=(Byte)id[i])return 0;
 return 1;
}

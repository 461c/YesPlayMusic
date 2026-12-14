// Device-independent layout. Only the visible list rows are painted.
static int dpi=96,width=1100,height=756,mx=-1,my=-1,bar,searchX,searchW;

static H dc,fonts[10],editBrush,hand,arrow;
static U ink,mutedText,bg,barBg,panel,accent,tint,rule,hoverColor;
#define WHITE 0xffffff
#define BLUE 0xe65b32
#define RED 0x5542fa
static int px(int n){return (n*dpi+48)/96;}
static void theme(void){
 int dark=st.dark;
 bg=dark?0x1c1817:WHITE;ink=dark?0xfaf7f6:0x231d1b;
 mutedText=dark?0xb4aaa7:0x817675;barBg=dark?0x252120:0xfcfbfb;
 panel=dark?0x302b29:0xf7f4f3;hoverColor=dark?0x39332f:0xfbf7f5;
 tint=dark?0x503528:0xffefe7;accent=dark?0xffae73:BLUE;rule=dark?0x423b37:0xeeeae9;
 DwmSetWindowAttribute(window,20,&dark,4);
 if(editBrush)DeleteObject(editBrush);
 editBrush=CreateSolidBrush(panel);
}
static void layout(void){
 bar=height-92;searchW=clamp(width-786,254);searchW=max(searchW,140);
 searchX=width-166-searchW;
 visible=max(1,(bar-208)/49);
 if(windowEdit){
  MoveWindow(windowEdit,px(searchX+37),px(29),px(searchW-69),px(24),1);
  ShowWindow(windowEdit,view==WORDS?0:5);
 }
}
static void fill(int x,int y,int w,int h,int r,U c){
 if(w<=0||h<=0)return;
 H b=CreateSolidBrush(c),o=SelectObject(dc,b);
 if(r<0)Ellipse(dc,px(x),px(y),px(x+w),px(y+h));
 else if(r)RoundRect(dc,px(x),px(y),px(x+w),px(y+h),px(r*2),px(r*2));
 else{Rect rect={px(x),px(y),px(x+w),px(y+h)};FillRect(dc,&rect,b);}
 SelectObject(dc,o);DeleteObject(b);
}
#include "symbols.h"
static void text(int x,int y,int w,int h,Str s,int f,U c,int center){
 if(w<=0||!s)return;
 if(f==7 && gdip){glyph(x+w/2-12,y+h/2-12,*s,c);return;}
 Rect r={px(x),px(y),px(x+w),px(y+h)};
 SelectObject(dc,fonts[f]);SetTextColor(dc,c);
 DrawTextW(dc,s,-1,&r,0x8000|0x800|0x20|4|center);
}
static void triangle(int x,int y,int d,int sz,U c){
 Point p[3]={{px(x-d*sz/2),px(y-sz)},{px(x-d*sz/2),px(y+sz)},{px(x+d*sz),px(y)}};
 H b=CreateSolidBrush(c),o=SelectObject(dc,b);Polygon(dc,p,3);SelectObject(dc,o);DeleteObject(b);
}
static void picture(int x,int y,int w,int h,int radius,int style){
 int l=px(x),t=px(y),a=px(x+w)-l,b=px(y+h)-t;
 H clip=0;
 if(radius){clip=CreateRoundRectRgn(l,t,l+a+1,t+b+1,px(2*radius),px(2*radius));SelectClipRgn(dc,clip);}
 if(style==-2 && image){
  H graphics=0;
  if(!GdipCreateFromHDC(dc,&graphics)){
   GdipSetInterpolationMode(graphics,5);GdipDrawImageRectI(graphics,image,l,t,a,b);GdipDeleteGraphics(graphics);
  }
 }else{
  if(style==-2)style=active()?st.now%5:2;
  int u=style==-1?1152:240,v=style==-1?256:240;
  BMI bm={40,u,-v,1,32,{0}};
  SetStretchBltMode(dc,4);
  StretchDIBits(dc,l,t,a,b,0,0,u,v,style==-1?hero:sleeve[style%5],&bm,0,0xcc0020);
 }
 if(clip){SelectClipRgn(dc,0);DeleteObject(clip);}
}
enum {
 A_HOME=1,A_LIB,A_LIKE,A_RECENT,A_QUEUE,A_RESULT,A_WORDS,A_PREFS,
 A_OPEN,A_FOLDER,A_TOGGLE,A_PREV,A_NEXT,A_MODE,A_MUTE,A_FAV,A_THEME,A_API,A_PLAYALL,A_GO,
 A_CLEAR,A_MINI,A_DIAG,A_BACK,A_QUIT,A_SHUFFLE,A_FIND,A_LIBRARY_SEARCH,A_TRAY,A_RESTORE,
 A_CLEAN,A_CLEARHISTORY,A_SEEK,A_VOLUME,A_RANDOM,A_PLAYLIST,A_TOP=100,A_ROW=1000,A_STAR=2000,A_LINE=3000
};
typedef struct {int id,x,y,w,h;} Hit;
static Hit buttons[420];static int hits,barHits;
static int inside(int x,int y,int w,int h){return mx>=x&&mx<x+w&&my>=y&&my<y+h;}
static int hit(int id,int x,int y,int w,int h){
 if(hits<LEN(buttons))buttons[hits++]=(Hit){id,x,y,w,h};
 return inside(x,y,w,h);
}
static int targetAt(void){
 for(int i=hits-1;i>=0;i--){
  Hit v=buttons[i];if(inside(v.x,v.y,v.w,v.h))return v.id;
 }
 return 0;
}
static void button(int id,int x,int y,int w,int h,Str s,int primary){
 int hov=hit(id,x,y,w,h);
 fill(x,y,w,h,10,primary?(hov?0xd04b22:BLUE):(hov?tint:panel));
 text(x,y-1,w,h,s,2,primary?WHITE:accent,1);
}
static void icon(int id,int x,int y,int size,Str s,U color){
 int on=hit(id,x,y,size,size);
 if(on)fill(x,y,size,size,9,panel);
 text(x,y,size,size,s,7,on?accent:color,1);
}
static void logo(int x,int y){
 fill(x,y,32,32,10,BLUE);
 for(int i=0;i<4;i++){int a=(int[]){9,20,15,7}[i];fill(x+7+5*i,y+16-a/2,3,a,2,WHITE);}
}
#include "panels.h"
static void header(void){
 logo(36,24);text(79,16,152,47,L"YesPlayMusic",8,ink,0);hit(A_HOME,32,16,190,45);
 Str tabs[]={L"首页",L"音乐库",L"我喜欢",L"最近播放"};
 int w=min(86,(searchX-220)/5);
 for(int i=0;i<4;i++){
  int x=215+i*w,hot=hit(A_HOME+i,x,21,w,39);
  if(view==i||hot)fill(x+3,21,w-6,38,10,view==i?tint:panel);
  text(x,20,w,39,tabs[i],2,view==i?accent:ink,1);
 }
 button(AC_DISCOVER,219+4*w,21,w-6,38,L"发现",0);
 button(AC_ACCOUNT,width-156,21,70,38,*userId?L"我的":L"登录",view==ACCOUNT);
 fill(searchX,21,searchW,38,12,panel);
 text(searchX,21,38,38,L"\xe721",7,mutedText,1);hit(A_FIND,searchX,21,searchW,38);
 if(*keyword)icon(A_CLEAR,searchX+searchW-34,24,31,L"\xe711",mutedText);
 icon(A_PREFS,width-78,20,40,L"\xe713",view==OPTIONS?accent:ink);
}
static Str charts[]={L"热歌榜",L"新歌榜",L"飙升榜",L"原创榜",L"电音榜"};
static Str chartIDs[]={L"3778678",L"3779629",L"19723756",L"2884035",L"1978921795"};
static void home(void){
 int x=40,y=93,w=width-80,side=w*31/100,left=w-side-20;
 int card=(w-80)/5;
 int h=clamp(bar-245-card,258);h=max(h,186);
 int k=y+h/2;
 picture(x,y,left,h,19,-1);
 text(x+30,k-77,left-51,30,L"Y E S P L A Y    /    N E X T",0,0xffece7,0);
 text(x+28,k-46,left-58,58,active()?L"继续聆听":L"从一首歌开始",6,WHITE,0);
 text(x+31,k+9,left-62,26,active()?now()->title:L"搜索在线音乐，或导入本地收藏",1,0xffeeea,0);
 int a=x+30,b=k+46;
 int hot=hit(A_TOGGLE,a,b,128,39);
 fill(a,b,128,39,20,hot?0xffdfce:WHITE);
 if(playing){fill(a+23,b+13,4,13,2,BLUE);fill(a+30,b+13,4,13,2,BLUE);}
 else triangle(a+27,b+20,1,7,BLUE);
 text(a+42,b,80,38,active()?(playing?L"暂停播放":L"继续播放"):L"打开音乐",2,BLUE,0);
 if(hit(A_FIND,a+145,b,111,39))fill(a+145,b,111,39,19,0x764239);
 text(a+145,b,111,39,L"搜索歌曲  ›",2,WHITE,1);
 int r=x+left+20;
 fill(r,y,side,h,19,st.dark?0x392821:0xffefe8);
 int size=min(148,min(h-20,side*44/100)),cx=r+side-size/2-12,cy=k-6;
 for(int i=size/2;i>size/5;i-=4){
  fill(cx-i,cy-i,i*2,i*2,-1,0x47352a);fill(cx-i+1,cy-i+1,i*2-2,i*2-2,-1,0x261c18);
 }
 fill(cx-size/5,cy-size/5,size*2/5,size*2/5,-1,BLUE);fill(cx-5,cy-5,10,10,-1,WHITE);
 text(r+22,k-75,side/2,30,L"本机收藏",0,accent,0);
 text(r+21,k-41,side-24,40,L"本地音乐",4,ink,0);
 int local=0;for(int i=0;i<st.count;i++)if(!isOnline(i))local++;
 wsprintfW(label,L"%d 首歌曲",local);
 text(r+23,k,side-30,29,label,1,mutedText,0);
 button(A_FOLDER,r+21,b,116,38,L"导入文件夹",1);
 int title=y+h+20;
 text(x,title,240,39,L"发现音乐",4,ink,0);
 text(width-255,title,216,39,L"网易云音乐   /   公开榜单",1,mutedText,2);
 int row=title+53;card=min(card,bar-row-47);
 int gap=(w-5*card)/4;
 for(int i=0;i<5;i++){
  int u=x+i*(card+gap);int over=hit(A_TOP+i,u,row,card,card+37);
  picture(u,row,card,card,14,i);
  text(u+15,row+10,card-25,26,L"Y P M    /    N E X T",0,WHITE,0);
  text(u+14,row+card-56,card-23,43,charts[i],4,WHITE,0);
  if(over){fill(u+card-47,row+13,34,34,-1,WHITE);triangle(u+card-31,row+30,1,8,BLUE);}
  Str subtitle[]={L"当下热门歌曲",L"新歌速递",L"人气上升最快",L"独立原创精选",L"电子音乐精选"};
  text(u+1,row+card+7,card,26,subtitle[i],2,over?accent:ink,0);
 }
}
static void timeLabel(int x,int y,int sec,U c){
 if(sec<0)sec=0;
 wsprintfW(label,L"%02d:%02d",sec/60,sec%60);text(x,y,54,24,label,0,c,1);
}
static void listPage(void){
 Str names[]={L"",L"音乐库",L"我喜欢的音乐",L"最近播放",L"播放队列",L"搜索结果",L"",L"",L"",L"离线音乐"};
 text(40,88,215,51,view==RESULTS?(picking?L"选择歌单":titleFor(resultKind)):names[view],5,ink,0);
 if(view==RESULTS){
  text(246,98,width-670,33,lastSearch,2,mutedText,0);
  button(AC_MORE,width-376,96,97,37,L"更多",0);
 }
 if(view==QUEUE||view==OFFLINE)button(AC_FILE,width-376,96,97,37,L"管理",0);
 if(view==LIBRARY){
  button(AC_FILE,205,96,116,37,L"曲库管理",0);
  button(A_FOLDER,width-392,96,115,37,L"导入文件夹",0);
 }
 if(view==HISTORY)button(A_CLEARHISTORY,width-394,96,120,37,L"清空记录",0);
 if(isCards()){
  button(AC_DISCOVER,width-264,96,100,37,L"发现",0);button(AC_ACCOUNT,width-153,96,112,37,L"账号曲库",0);
 }else if(viewCount){button(A_PLAYALL,width-263,96,114,37,L"播放全部",1);button(A_SHUFFLE,width-137,96,97,37,L"随机播放",0);}
 else if(view==LIBRARY)button(A_OPEN,width-170,96,130,37,L"打开音乐",1);
 wsprintfW(label,isCards()?L"共 %d 项":L"共 %d 首",viewCount);text(43,139,120,24,label,1,mutedText,0);
 if(view==LIBRARY&&*keyword)text(160,139,width-320,24,keyword,1,accent,0);
 if(view==RESULTS&&(searchType(resultKind)||(resultKind==LIST&&st.local))){
  if(pageOffset)button(AC_PREV,width-246,138,90,29,L"上一页",0);
  if(viewCount>=(resultKind==LIST?300:60))button(AC_NEXT,width-140,138,90,29,L"下一页",0);
 }else text(width-283,139,243,24,isCards()?L"点击打开详情":L"右键歌曲可管理播放队列",0,mutedText,2);
 if(view==RESULTS)text(160,139,width-440,24,st.local?L"本地兼容 API":L"网易云音乐  ·  公开接口",1,mutedText,0);
 int artist=width*44/100,album=width*64/100;
 if(!viewCount){
  text(48,bar/2-10,width-96,46,view==RESULTS?statusText:view==LIBRARY?L"拖入音乐文件或文件夹，建立你的音乐库":L"这里还没有歌曲",3,mutedText,1);
  if(!searching)button(view==RESULTS?A_PREFS:A_OPEN,width/2-69,bar/2+56,138,40,view==RESULTS?L"音乐源设置":L"打开音乐",1);
  return;
 }
 text(44,173,45,26,L"#",0,mutedText,1);text(99,173,165,26,isCards()?L"名称":L"歌曲",0,mutedText,0);
 text(artist,173,130,26,isCards()?L"作者":L"歌手",0,mutedText,0);text(album,173,130,26,isCards()?L"内容":L"专辑",0,mutedText,0);
 if(!isCards())text(width-159,173,55,26,L"时长",0,mutedText,1);
 fill(40,201,width-80,1,0,rule);
 for(int i=0;i<visible&&top+i<viewCount;i++){
  int n=top+i,y=207+i*49,index=rowIndex(n);Song *s=rowSong(n);
  int on=!isCards()&&active()&&index==st.now,over=hit(A_ROW+i,34,y,width-68,47);
  if(on||over)fill(34,y,width-68,47,9,on?tint:hoverColor);
  if(on)text(44,y,45,47,L"\xe995",7,accent,1);
  else{wsprintfW(label,L"%02d",n+1);text(44,y,45,47,label,1,mutedText,1);}
  text(99,y,artist-123,47,s->title,2,on?accent:ink,0);
  text(artist,y,album-artist-23,47,s->artist,1,mutedText,0);
  text(album,y,width-album-177,47,s->album,1,mutedText,0);
  if(isCards()){text(width-117,y,66,47,L"打开  ›",1,accent,1);continue;}
  if(s->seconds)timeLabel(width-159,y+12,s->seconds,mutedText);
  else text(width-159,y,54,47,L"—",0,mutedText,1);
  int liked=index>=0 && lib[index].liked;
  icon(A_STAR+i,width-87,y+6,35,liked?L"\xeb52":L"\xeb51",liked?RED:mutedText);
 }
 if(viewCount>visible){
  int size=bar-212,thumb=max(23,size*visible/viewCount);
  fill(width-17,206+(size-thumb)*top/(viewCount-visible),5,thumb,3,rule);
 }
}
static void wordsPage(void){
 int side=width*46/100,sz=min(side-116,bar-226),x=(side-sz)/2,y=(bar-sz-70)/2;
 icon(A_BACK,30,22,42,L"\xe70d",ink);
 button(AC_TRANSLATE,width-268,16,92,34,translate?L"隐藏翻译":L"显示翻译",0);
 button(AC_LYRICS,width-157,16,124,34,L"桌面歌词",0);
 picture(x,y,sz,sz,20,-2);
 text(x,y+sz+22,sz,34,active()?now()->title:L"暂无歌曲",4,ink,1);
 text(x,y+sz+61,sz,26,active()?now()->artist:L"选择一首音乐开始播放",2,mutedText,1);
 int center=bar/2-18;
 if(!lineCount){
  text(side,center-20,width-side-44,50,loadingLyrics?L"正在加载歌词…":L"暂无同步歌词",4,mutedText,1);
  if(active()&&!isOnline(st.now))text(side,center+33,width-side-44,33,L"支持歌曲同目录下的同名 .lrc 文件",1,mutedText,1);
  return;
 }
 for(int d=-5;d<=5;d++){
  int i=max(0,currentLine)+d,row=center+d*62;
  if(i<0||i>=lineCount||row<56||row+56>bar)continue;
  int over=hit(A_LINE+d+6,side-10,row,width-side-28,54);
  if(over)fill(side-10,row,width-side-28,54,12,panel);
  int t=translate?lineAt(translated,translations,lines[i].ms+120):-1;
  int show=t>=0&&translated[t].ms>=lines[i].ms-120;
  text(side,row,width-side-48,show?35:54,lines[i].text,i==currentLine?3+lyricSize:3,i==currentLine?accent:mutedText,0);
  if(show)text(side,row+34,width-side-48,22,translated[t].text,1,mutedText,0);
 }
}
static void settingsPage(void){
 int x=(width-760)/2;
 text(x,92,600,49,L"设置",5,ink,0);
 Str titles[]={L"外观",L"在线音乐源",L"导入音乐",L"进程内存",L"后台播放",L"整理曲库"};
#ifdef WITH_RUNTIME
 if(managed)put(label,apiStatus());else
#endif
 wsprintfW(label,L"127.0.0.1:%d  ·  %s",apiPort,*apiIP?L"使用配置的 realIP":L"独立的本地兼容服务");
 Str subtitles[]={L"切换浅色与深色主题",st.local?label:L"直接访问网易云公开接口，不读取登录信息",
 L"选择音频文件，或将文件夹拖入窗口",L"查看本进程的工作集和专用提交量",L"隐藏窗口后使用托盘图标控制播放",L"仅移除已丢失的本地路径，不删除文件"};
 Str labels[]={st.dark?L"深色":L"浅色",st.local?L"本地 API":L"公开接口",L"打开音乐",L"查看详情",L"收至托盘",L"清理失效项"};
 int ids[]={A_THEME,A_API,A_OPEN,A_DIAG,A_TRAY,A_CLEAN};
 int step=min(76,(bar-170)/6);
 button(AC_GENERAL,x+367,95,115,37,L"常规",settingsTab==0);
 button(AC_PLAYBACK,x+495,95,115,37,L"播放",settingsTab==1);
 button(AC_ADVANCED,x+623,95,134,37,L"离线与记录",settingsTab==2);
 if(settingsTab){extraSettings(x,step);return;}
 for(int i=0;i<6;i++){
  int y=153+i*step;
  fill(x,y,760,1,0,rule);
  text(x+3,y+3,420,step/2,titles[i],2,ink,0);
  text(x+3,y+step/2-1,580,step/2,subtitles[i],1,mutedText,0);
  button(ids[i],x+630,y+(step-36)/2,127,36,labels[i],0);
 }
}
static int rangeX,rangeW,volX;
static void controls(void){
 int c=width/2,y=bar+33;
 fill(0,bar,width,92,0,barBg);fill(0,bar,width,1,0,rule);
 picture(33,bar+18,56,56,8,-2);hit(A_WORDS,32,bar+15,62,62);
 int tw=c-312;
 text(103,bar+19,tw,28,active()?now()->title:L"尚未播放",2,ink,0);
 text(103,bar+47,tw,23,resolving?L"正在获取播放地址…":failed?L"播放失败，点击重试":active()?now()->artist:L"选择或拖入音乐",1,failed?RED:mutedText,0);
 hit(A_WORDS,101,bar+14,tw,65);
 int liked=active()&&lib[st.now].liked;
 icon(A_FAV,c-205,y-6,34,liked?L"\xeb52":L"\xeb51",liked?RED:mutedText);
 icon(A_MODE,c-137,y-18,36,st.mode==RANDOM?L"\xe8b1":st.mode==ONE?L"\xe8ed":L"\xe8ee",st.mode==LOOP?mutedText:accent);
 for(int d=-1;d<=1;d+=2){
  int x=c+d*61;
  if(hit(d>0?A_NEXT:A_PREV,x-17,y-17,34,34))fill(x-17,y-17,34,34,10,panel);
  triangle(x,y,d,8,ink);fill(x+d*10-1,y-8,3,16,1,ink);
 }
 fill(c-21,y-21,42,42,-1,hit(A_TOGGLE,c-22,y-22,44,44)?BLUE:ink);
 U playColor=st.dark&&!inside(c-22,y-22,44,44)?bg:WHITE;
 if(playing){fill(c-7,y-8,5,16,2,playColor);fill(c+2,y-8,5,16,2,playColor);}
 else triangle(c-1,y,1,9,playColor);
 icon(A_QUEUE,c+101,y-18,36,L"\xe142",view==QUEUE?accent:mutedText);
 rangeX=c-129;rangeW=258;
 int progress=duration?clamp((int)(elapsed*rangeW/duration),rangeW):0;
 timeLabel(rangeX-58,bar+55,(int)(elapsed/10000000),mutedText);
 timeLabel(c+133,bar+55,(int)(duration/10000000),mutedText);
 hit(A_SEEK,rangeX-4,bar+56,rangeW+8,25);
 fill(rangeX,bar+66,rangeW,4,2,rule);fill(rangeX,bar+66,progress,4,2,accent);
 fill(rangeX+progress-5,bar+63,10,10,-1,accent);
 volX=width-205;
 icon(A_MUTE,volX-39,bar+29,34,!volume?L"\xe74f":L"\xe767",ink);
 hit(A_VOLUME,volX-3,bar+31,94,30);
 fill(volX,bar+44,88,4,2,rule);fill(volX,bar+44,volume*88/100,4,2,accent);
 fill(volX+volume*88/100-5,bar+41,10,10,-1,accent);
 if(hit(A_WORDS,width-91,bar+26,46,40)||view==WORDS)fill(width-91,bar+26,46,40,9,tint);
 text(width-91,bar+26,46,40,L"词",3,view==WORDS?accent:ink,1);
 if(downloads){wsprintfW(label,L"保存中  %d / %d",dlHead,downloads);text(width-256,bar+64,170,20,label,0,accent,1);}
}
static void draw(int barOnly){
 if(!barOnly){
  hits=0;fill(0,0,width,height,0,bg);
  if(view!=WORDS)header();
  if(view==HOME)home();else if(view==ACCOUNT)accountPage();else if(view==WORDS)wordsPage();else if(view==OPTIONS)settingsPage();else listPage();
  if(*notice){
   int w=min(width-48,len(notice)*15+56);
   fill((width-w)/2,bar-59,w,41,12,0x352b26);
   text((width-w)/2,bar-59,w,41,notice,1,WHITE,1);
  }
  barHits=hits;
 }else hits=barHits;
 controls();
}
static void paint(H target,int barOnly){
 int w=px(width)+5,off=barOnly?px(bar):0,h=px(height)+5-off;
 dc=CreateCompatibleDC(target);H bmp=CreateCompatibleBitmap(target,w,h);
 H original=SelectObject(dc,bmp);SelectObject(dc,GetStockObject(8));SetBkMode(dc,1);
  int savedBar=bar;
 if(barOnly){bar=0;my-=savedBar;}
 draw(barOnly);
 if(barOnly){
  my+=savedBar;bar=savedBar;
  for(int i=barHits;i<hits;i++)buttons[i].y+=savedBar;
 }
 BitBlt(target,0,off,w,h,dc,0,0,0xcc0020);
 SelectObject(dc,original);DeleteObject(bmp);DeleteDC(dc);
}

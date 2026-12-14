// Only an explicit login/restore action enables the session. Credentials are
// scoped to this app, the Windows user and the chosen loopback endpoint.
#define SESSION_LEN 1200
static W session[SESSION_LEN],userId[24],nick[100],qrKey[192],authStatus[160];
static W cacheDir[420];
static int quality=2,offline,translate=1,lyricSize=1,autoTray,hotkeys,cacheMB=2048;
static int autoCache,sleepMinutes,scrobbleEnabled;
static U sleepUntil,authRev,qrNext;
static int authBusy,pollCount;
static Str levels[]={L"standard",L"higher",L"exhigh",L"lossless",L"hires"};
static Str qualities[]={L"标准",L"较高",L"极高",L"无损",L"Hi-Res"};
static int pref(Str key,int def,int hi){
 W b[24];GetPrivateProfileStringW(L"player",key,L"",b,LEN(b),prefsFile);
 return digits(b)?clamp(asInt(b),hi):def;
}
static void setPref(Str name,int n){
 W b[24];wsprintfW(b,L"%d",n);
 if(*prefsFile)WritePrivateProfileStringW(L"player",name,b,prefsFile);
}
static void loadPrefs(Str dir){
 put(baseDir,dir);put(prefsFile,dir);cat(prefsFile,L"\\settings.ini");
 put(cacheDir,dir);cat(cacheDir,L"\\Audio");CreateDirectoryW(cacheDir,0);
 quality=pref(L"quality",2,4);translate=pref(L"translation",1,1);
 lyricSize=pref(L"lyricSize",1,2);autoTray=pref(L"autoTray",0,1);
 hotkeys=pref(L"hotkeys",0,1);offline=pref(L"offline",0,1);
 autoCache=pref(L"autoCache",0,1);cacheMB=max(128,pref(L"cacheMB",2048,32768));
 scrobbleEnabled=pref(L"scrobble",0,1);
}
static void wipe(H p,Q n){volatile Byte *v=p;while(n--)*v++=0;}
static void credTarget(W *target){
#ifdef WITH_RUNTIME
 if(managed){str(target,L"YesPlayMusicNext/Embedded",32);return;}
#endif
 wsprintfW(target,L"YesPlayMusicNext/Loopback/%d",apiPort);}
static int saveLogin(void){
 W target[80];credTarget(target);
 Credential c={0};c.type=1;c.target=target;c.user=L"YesPlayMusic Next";
 c.size=len(session)*2;c.blob=(Byte*)session;c.persist=2;
 return c.size && c.size<=2560 && CredWriteW(&c,0);
}
static int validHeader(Str s){
 if(!prefix(s,L"Cookie: MUSIC_U=")||len(s)<18)return 0;
 for(;*s;s++)if(*s<32||*s>126)return 0;
 return 1;
}
static int restoreLogin(void){
 W target[80];credTarget(target);Credential *c=0;
 if(!CredReadW(target,1,0,&c))return 0;
 zero(session,sizeof session);
 if(c->size<sizeof session&&!(c->size&1))copy(session,c->blob,c->size);
 wipe(c->blob,c->size);CredFree(c);
 if(!validHeader(session)){wipe(session,sizeof session);return 0;}
 return 1;
}
static void forgetLogin(void){
 W target[80];credTarget(target);CredDeleteW(target,1,0);
 wipe(session,sizeof session);*nick=*userId=0;
}
static int cookiePart(Str s,Str key,W *out,int cap){
 for(;s && *s;){
  while(*s==' '||*s==';'||*s==',')s++;
  if(prefix(s,key)){
   s+=len(key);int k=0;
   while(*s&&*s!=';'&&*s!=','&&*s!=' '){
    if(*s<33||*s>126||k>=cap-1)return 0;
    out[k++]=*s++;
   }
   out[k]=0;return k>0;
  }
  while(*s&&*s!=';'&&*s!=',')s++;
 }
 return 0;
}
static int makeSession(Str cookies,W *out,int cap){
 W *u=alloc(SESSION_LEN*2),csrf[160]={0};int ok=0;
 if(u&&cookiePart(cookies,L"MUSIC_U=",u,SESSION_LEN)){
  str(out,L"Cookie: MUSIC_U=",cap);ok=add(out,cap,u);
  if(cookiePart(cookies,L"__csrf=",csrf,LEN(csrf)))
   ok=ok&&add(out,cap,L"; __csrf=")&&add(out,cap,csrf);
  ok=ok&&validHeader(out);
 }
 if(!ok)out[0]=0;
 if(u)wipe(u,SESSION_LEN*2);
 dispose(u);wipe(csrf,sizeof csrf);return ok;
}

static H qrImage,qrStream;
static int resultKind=SEARCH,pageOffset,translations,usingDisk,downloads,dlHead,dlOk,dlBad;
static int fmPlaying,fmRequest,loggedPlay;
static Line translated[MAX_LRC];
static W dlQueue[MAX_QUEUE][24],resultQuery[180],queueList[24],pickTrack[24],viewUser[24];
static int picking,downloadRunning;
static U taskRev;
static void clearQR(void){
 if(qrImage)GdipDisposeImage(qrImage);
 if(qrStream){Methods **s=qrStream;(*s)->release(s);}
 qrImage=qrStream=0;
}
static void cancelQR(void){
 authRev++;authBusy=0;qrNext=0;*qrKey=0;clearQR();
}
static void cancelDownloads(void){
 for(int i=10;i<12;i++)if(jobs[i])__atomic_store_n(&jobs[i]->cancel,1,__ATOMIC_RELEASE);
 dlHead=downloads=dlOk=dlBad=0;
}
static int requireLocal(void){
 if(offline){toast(L"已开启离线模式，请先在设置中关闭");return 0;}
 if(!st.local){toast(L"此功能需要本地 API，请在账号页连接");return 0;}
 return 1;
}
static int requireUser(void){
 if(!requireLocal())return 0;
 if(!*userId){toast(L"请先在账号页扫码登录或恢复会话");return 0;}
 return 1;
}
static void logoutUser(int remove){
 cancelQR();cancelDownloads();taskRev++;searchRev++;
 if(remove)forgetLogin();
 else{wipe(session,sizeof session);*nick=*userId=0;}
 *authStatus=0;*pickTrack=0;picking=0;
 resultCount=searching=0;put(statusText,L"请重新搜索");rebuild();refresh();
}
static void authRequest(int kind){
 if(!requireLocal())return;
 qrNext=0;
 authBusy=launch(kind,kind==QIMAGE||kind==QCHECK?qrKey:L"",authRev);
 if(!authBusy)put(authStatus,L"请求失败，请重试");
}
static void startLogin(int restore){
 if(offline){toast(L"请先关闭离线模式");return;}
#ifdef WITH_RUNTIME
 if(managed){
  if(!livePort()){toast(apiStatus());return;}
  put(label,L"使用播放器内置的本机 API 连接网易云音乐？");
 }else
#endif
 wsprintfW(label,L"登录将通过 127.0.0.1:%d 的本地 API 处理。请确认此端口运行的是你信任的服务。继续吗？",apiPort);
 if(MessageBoxW(window,label,L"连接本地音乐服务",0x24)!=6)return;
 logoutUser(0);st.local=1;dirty=1;pollCount=0;
 if(restore){
  if(!restoreLogin()){put(authStatus,L"未找到此端口的已保存登录，请扫码");return;}
  put(authStatus,L"正在验证登录…");authRequest(PROFILE);
 }else{put(authStatus,L"正在获取二维码…");authRequest(QKEY);}
}
static void handleLogin(Job *j){
 if(j->token!=authRev)return;
 authBusy=0;
 if(j->kind==QKEY&&j->n){
  put(qrKey,j->url);authRequest(QIMAGE);return;
 }
 if(j->kind==QIMAGE&&j->n&&gdip){
  clearQR();qrStream=SHCreateMemStream(j->payload,j->n);
  if(qrStream&&!GdipLoadImageFromStream(qrStream,&qrImage)&&qrImage){
   put(authStatus,L"请用网易云音乐手机应用扫码");qrNext=GetTickCount()+2000;return;
  }
 }
 if(j->kind==QCHECK){
  if((j->code==801||j->code==802)&&++pollCount<75){
   put(authStatus,j->code==801?L"等待扫码…":L"请在手机上确认登录");qrNext=GetTickCount()+2000;return;
  }
  if(j->code==803&&j->n){
   clearQR();put(session,j->url);put(authStatus,L"已授权，正在读取账号…");authRequest(PROFILE);return;
  }
  clearQR();put(authStatus,L"二维码已失效或未获授权，请重新扫码");return;
 }
 if(j->kind==PROFILE){
  if(j->n){
   put(nick,*j->url?j->url:L"网易云用户");put(userId,j->other);
   put(authStatus,L"已连接，可使用账号曲库和授权音质");
   if(*qrKey && MessageBoxW(window,L"将此登录保存在 Windows 凭据管理器中？下次可点击恢复登录。",L"登录成功",0x24)==6){
    if(!saveLogin())toast(L"未保存凭据，本次登录仍有效");
   }
   *qrKey=0;return;
  }
  wipe(session,sizeof session);*userId=0;put(authStatus,L"无法验证登录，请重新扫码");return;
 }
 clearQR();put(authStatus,L"未取得二维码，请检查本地 API 是否已启动");
}
static void enqueue(Str id){
 if(!digits(id)||cached(id)||downloads>=MAX_QUEUE)return;
 for(int i=dlHead;i<downloads;i++)if(eq(dlQueue[i],id))return;
 put(dlQueue[downloads],id);downloads++;
}
static void nextDownload(void){
 if(downloadRunning||offline||!st.local)return;
 if(dlHead<downloads){
  downloadRunning=launch(DOWNLOAD,dlQueue[dlHead],taskRev);
  if(!downloadRunning){cancelDownloads();toast(L"无法启动下载");}
 }else if(downloads){
  wsprintfW(label,L"离线保存完成：成功 %d 首，未获授权或失败 %d 首",dlOk,dlBad);
  toast(label);downloads=dlHead=dlOk=dlBad=0;
 }
}
static void saveOne(Str id){
 if(!requireLocal()||!digits(id))return;
 if(cached(id)){toast(L"此歌曲已在离线库");return;}
 enqueue(id);nextDownload();toast(L"已加入离线保存队列");
}
static int mutationBusy;
static void mutate(int kind,Str id,Str other,Str prompt){
 if(!requireUser())return;
 if(mutationBusy){toast(L"上一项账号操作还在处理中");return;}
 W selected[180],second[32];U rev=taskRev;
 put(selected,id);put(second,other);
 if(prompt&&MessageBoxW(window,prompt,L"确认网易云账号操作",0x124)!=6)return;
 if(rev!=taskRev||offline||!*userId)return;
 mutationBusy=launchEx(kind,selected,taskRev,second,0);
 if(!mutationBusy)toast(L"请求未发出");
}
static void allPage(int kind,Str q,int offset,Str other){
 if(offline){toast(L"离线模式下请使用本地曲库");return;}
 if((kind==DAILY||kind==FM||kind==CLOUD||kind==USER_HISTORY||
     kind==USER_ARTISTS||kind==USER_ALBUMS||kind==USER_VIDEOS||
     kind==RECOMMENDED||kind==INTELLIGENCE)&&!requireUser())return;
 if((kind==FOLLOWING||kind==FANS||kind==ARTIST_VIDEOS||kind==NEW_SONGS||kind==SIMILAR)&&!requireLocal())return;
 if(searchType(kind)&&!q[0]){toast(L"请先在顶部输入关键词");SetFocus(windowEdit);return;}
 if(!searchType(kind)&&*q&&(!digits(q)||len(q)>22)){toast(L"请输入有效的数字 ID");return;}
 if(!launchEx(kind,q,searchRev+1,other,offset)){toast(L"请求未发出");return;}
 resultKind=kind;pageOffset=offset;resultCount=0;searchRev++;searching=1;
 put(resultQuery,q);put(lastSearch,q);picking=0;
 put(statusText,L"正在连接音乐服务…");navigate(RESULTS);
}
static void page(int kind,Str id){allPage(kind,id,0,L"");}
static void storeLyric(Str id,Str suffix,Line *items,int count){
 if(!count||!cached(id))return;
 W path[480];if(!cachePath(id,path,LEN(path),suffix))return;
 H f=CreateFileW(path,0x40000000,0,0,2,0x80,0);if(f==BAD)return;
 W bom=0xfeff;int ok=writeAll(f,&bom,2);
 for(int i=0;i<count&&ok;i++){
  int ms=items[i].ms;
  wsprintfW(label,L"[%02d:%02d.%03d]%s\r\n",ms/60000,(ms/1000)%60,ms%1000,items[i].text);
  ok=writeAll(f,label,len(label)*2);
 }
 CloseHandle(f);if(!ok)DeleteFileW(path);
}
static void storeCurrentLyrics(void){
 if(!active()||!isOnline(st.now)||!cached(now()->id))return;
 storeLyric(now()->id,L".lrc",lines,lineCount);
 storeLyric(now()->id,L".tlrc",translated,translations);
}
static void readTranslation(Str id){
 W p[480];if(!cachePath(id,p,LEN(p),L".tlrc"))return;
 Byte *b=alloc(270000);if(!b)return;
 U n=readBytes(p,b,269998);
 if(n>2&&b[0]==255&&b[1]==254)translations=parseLyrics((W*)b+1,translated);
 dispose(b);
}
static void handleExtra(Job *j){
 if(j->kind==MV_URL){if(j->token==mvRev&&!offline)playVideo(j->query,j->url);return;}
 if(j->kind>=QKEY&&j->kind<=PROFILE){handleLogin(j);return;}
 if(j->kind==DOWNLOAD){
  downloadRunning=0;
  if(j->token==taskRev&&downloads){
   if(j->n<0){cancelDownloads();toast(L"离线容量不足，请调整限额或移除已保存歌曲");return;}
   if(j->n>0){
    dlOk++;if(active()&&eq(now()->id,j->query))storeCurrentLyrics();
    if(view==OFFLINE)rebuild();
   }else dlBad++;
   dlHead++;
  }
  nextDownload();return;
 }
 if(j->kind==PLAYLOG)return;
 mutationBusy=0;
 if(j->token!=taskRev)return;
 if(!j->n){toast(L"操作未成功，请检查登录状态和歌单权限");return;}
 toast(L"账号操作已成功");
 if(j->kind==NEW_LIST||j->kind==DELETE_LIST||j->kind==ADD_TO_LIST)page(BY_USER,userId);
 if(j->kind==REMOVE_TRACK&&resultKind==LIST&&eq(resultQuery,j->other))page(LIST,resultQuery);
 if(j->kind==FM_SKIP){fmRequest=1;page(FM,L"");}
}
static void reportPlay(void){
 if(!scrobbleEnabled||loggedPlay||!st.local||!*userId||!active()||offline||!isOnline(st.now))return;
 if(elapsed<300000000&&(!duration||elapsed<duration/2))return;
 W sec[24];wsprintfW(sec,L"%d",(int)(elapsed/10000000));
 loggedPlay=launchEx(PLAYLOG,now()->id,taskRev,sec,0);
}
static void openItem(int row){
 if(row<0||row>=resultCount)return;
 Song *s=&results[row];int type=collection(resultKind);
 if(!digits(s->id))return;
 if(picking&&type==LIST){
  wsprintfW(label,L"将选中的歌曲添加到云端歌单“%s”？",s->title);
  mutate(ADD_TO_LIST,pickTrack,s->id,label);return;
 }
 if(type==FIND_VIDEOS){
  if(offline){toast(L"离线模式下无法打开 MV");return;}
  if(!st.local)videoPage(s->id);
  else if(launch(MV_URL,s->id,++mvRev))toast(L"正在加载 MV…");
  return;
 }
 if(type==BY_USER)put(viewUser,s->title);
 W id[24];put(id,s->id);page(type,id);
}

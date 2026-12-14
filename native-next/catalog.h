// Non-song lists reuse the existing virtualized row layout but never enter
// the audio queue. IDs stay decimal strings to preserve service precision.
enum {
 SEARCH=1,LIST,SONG,STREAM,LYRIC,COVER,
 QKEY,QIMAGE,QCHECK,PROFILE,DOWNLOAD,
 FIRST_PAGE, BY_ARTIST=FIRST_PAGE,BY_ALBUM,BY_USER,TOP_LISTS,NEW_ALBUMS,
 FIND_LISTS,FIND_ALBUMS,FIND_ARTISTS,FIND_USERS,FIND_VIDEOS,ARTIST_ALBUMS,
 ARTIST_VIDEOS,DAILY,FM,CLOUD,USER_HISTORY,USER_ARTISTS,USER_ALBUMS,
 USER_VIDEOS,RECOMMENDED,NEW_SONGS,SIMILAR,INTELLIGENCE,FOLLOWING,FANS,LAST_PAGE,
 LIKE,UNLIKE,SUBSCRIBE,UNSUBSCRIBE,NEW_LIST,ADD_TO_LIST,REMOVE_TRACK,
 DELETE_LIST,PLAYLOG,FM_SKIP,SIGNIN,BOOKMARK_ARTIST,BOOKMARK_ALBUM,
 UNBOOKMARK_ARTIST,UNBOOKMARK_ALBUM,MV_URL
};
static int collection(int kind){
 switch(kind){
 case BY_USER:case TOP_LISTS:case FIND_LISTS:case RECOMMENDED:return LIST;
 case NEW_ALBUMS:case FIND_ALBUMS:case ARTIST_ALBUMS:case USER_ALBUMS:return BY_ALBUM;
 case FIND_ARTISTS:case USER_ARTISTS:case SIMILAR:return BY_ARTIST;
 case FOLLOWING:case FANS:case FIND_USERS:return BY_USER;
 case FIND_VIDEOS:case ARTIST_VIDEOS:case USER_VIDEOS:return FIND_VIDEOS;
 default:return 0;
 }
}
static Str titleFor(int kind){
 switch(kind){
 case FANS:return L"粉丝";case FOLLOWING:return L"关注列表";
 case LIST:return L"歌单";case SONG:return L"歌曲";case BY_ARTIST:return L"歌手热门歌曲";
 case BY_ALBUM:return L"专辑歌曲";case BY_USER:return L"用户歌单";case TOP_LISTS:return L"热门歌单";
 case NEW_ALBUMS:return L"新碟上架";case FIND_LISTS:return L"歌单搜索";
 case FIND_ARTISTS:return L"歌手搜索";case FIND_ALBUMS:return L"专辑搜索";
 case FIND_USERS:return L"用户搜索";case FIND_VIDEOS:return L"音乐视频";
 case ARTIST_ALBUMS:return L"歌手专辑";case ARTIST_VIDEOS:return L"歌手 MV";
 case DAILY:return L"每日推荐";case FM:return L"私人 FM";case CLOUD:return L"音乐云盘";
 case USER_HISTORY:return L"听歌排行";case USER_ARTISTS:return L"收藏歌手";
 case USER_ALBUMS:return L"收藏专辑";case USER_VIDEOS:return L"收藏 MV";
 case RECOMMENDED:return L"推荐歌单";case NEW_SONGS:return L"新歌速递";
 case SIMILAR:return L"相似歌手";case INTELLIGENCE:return L"心动模式";
 default:return L"搜索结果";
 }
}
static int searchType(int kind){
 switch(kind){
 case SEARCH:return 1;case FIND_ALBUMS:return 10;case FIND_ARTISTS:return 100;
 case FIND_LISTS:return 1000;case FIND_USERS:return 1002;case FIND_VIDEOS:return 1004;
 default:return 0;
 }
}
static int readCollection(Str json,int kind,Song *rows){
 Str data=field(json,L"result");if(!data||*data!='{')data=json;
 Str array=0;int type=collection(kind);
 if(type==LIST){
  array=field(data,L"playlists");if(!array)array=field(data,L"playlist");
  if(!array)array=field(data,L"recommend");
 }else if(type==BY_ALBUM){
  array=field(data,L"albums");if(!array)array=field(data,L"hotAlbums");
 }else if(type==BY_ARTIST)array=field(data,L"artists");
 else if(type==BY_USER)array=field(data,L"userprofiles");
 else array=field(data,L"mvs");
 if(kind==FOLLOWING)array=field(json,L"follow");
 if(kind==FANS)array=field(json,L"followeds");
 if(!array)array=field(json,L"data");
 int count=0;
 for(Str p=first(array);p&&*p=='{'&&count<MAX_RESULTS;){
  Song *s=&rows[count];zero(s,sizeof *s);
  prop(p,"id",s->id);prop(p,"name",s->title);
  if(type==BY_USER){prop(p,"userId",s->id);prop(p,"nickname",s->title);}
  if(type==LIST)prop(field(p,L"creator"),"nickname",s->artist);
  else if(type==BY_ALBUM)prop(field(p,L"artist"),"name",s->artist);
  else prop(p,"artistName",s->artist);
  if(!*s->artist)prop(p,"signature",s->artist);
  if(type==LIST)prop(p,"trackCount",s->album);
  else if(type==BY_ARTIST)prop(p,"musicSize",s->album);
  else if(type==BY_ALBUM)prop(p,"size",s->album);
  if(*s->album)cat(s->album,L" 首");
  if(digits(s->id)&&*s->title)count++;
  p=ws(skip(p));if(!p||*p!=',')break;p=ws(p+1);
 }
 return count;
}
static int extraPath(Job *j){
 Str q=j->query;W *p=j->path;
 if(*q&&!digits(q)&&j->kind!=QIMAGE&&j->kind!=QCHECK&&j->kind!=NEW_LIST)return 0;
 if(j->kind>=LIKE && !j->local)return 0;
 switch(j->kind){
 case MV_URL:wsprintfW(p,L"/mv/url?id=%s&r=1080",q);break;
 case FOLLOWING:wsprintfW(p,L"/user/follows?uid=%s&limit=200",q);break;
 case FANS:wsprintfW(p,L"/user/followeds?uid=%s&limit=200",q);break;
 case QKEY:put(j->path,L"/login/qr/key?type=1");break;
 case QIMAGE:case QCHECK:
  if(!encodeQuery(q,j->encoded,LEN(j->encoded)))return 0;
  wsprintfW(p,j->kind==QIMAGE?L"/login/qr/create?qrimg=true&key=%s":L"/login/qr/check?key=%s",j->encoded);break;
 case PROFILE:put(j->path,L"/user/account?nocache=true");break;
 case DOWNLOAD:wsprintfW(p,L"/song/download/url?id=%s&br=%d",q,j->quality>=3?999000:j->quality==2?320000:j->quality?192000:128000);break;
 case BY_ARTIST:wsprintfW(p,j->local?L"/artists?id=%s":L"/api/artist/%s?limit=100",q);break;
 case BY_ALBUM:wsprintfW(p,j->local?L"/album?id=%s":L"/api/album/%s?limit=300",q);break;
 case BY_USER:wsprintfW(p,j->local?L"/user/playlist?uid=%s&limit=300":L"/api/user/playlist/?uid=%s&limit=300&offset=0",q);break;
 case USER_HISTORY:wsprintfW(p,L"/user/record?uid=%s&type=1",q);break;
 case TOP_LISTS:put(j->path,j->local?L"/top/playlist?limit=60":L"/api/playlist/list?cat=全部&order=hot&limit=60&offset=0");break;
 case NEW_ALBUMS:put(j->path,j->local?L"/album/new?limit=60":L"/api/album/new?area=ALL&limit=60&offset=0");break;
 case ARTIST_ALBUMS:wsprintfW(p,j->local?L"/artist/album?id=%s&limit=100":L"/api/artist/albums/%s?limit=100",q);break;
 case ARTIST_VIDEOS:wsprintfW(p,L"/artist/mv?id=%s&limit=100",q);break;
 case DAILY:put(j->path,L"/recommend/songs?limit=100");break;
 case FM:put(j->path,L"/personal_fm?mode=DEFAULT");break;
 case CLOUD:put(j->path,L"/user/cloud?limit=300");break;
 case USER_ARTISTS:put(j->path,L"/artist/sublist?limit=300");break;
 case USER_ALBUMS:put(j->path,L"/album/sublist?limit=300");break;
 case USER_VIDEOS:put(j->path,L"/mv/sublist?limit=300");break;
 case RECOMMENDED:put(j->path,L"/recommend/resource?limit=60");break;
 case NEW_SONGS:put(j->path,L"/top/song?type=0");break;
 case SIMILAR:wsprintfW(p,L"/simi/artist?id=%s",q);break;
 case INTELLIGENCE:wsprintfW(p,L"/playmode/intelligence/list?id=%s&sid=%s&pid=%s",q,q,j->other);break;
 case LIKE:case UNLIKE:wsprintfW(p,L"/like?id=%s&like=%s",q,j->kind==LIKE?L"true":L"false");break;
 case SUBSCRIBE:case UNSUBSCRIBE:wsprintfW(p,L"/playlist/subscribe?id=%s&t=%d",q,j->kind==SUBSCRIBE?1:2);break;
 case BOOKMARK_ARTIST:case UNBOOKMARK_ARTIST:wsprintfW(p,L"/artist/sub?id=%s&t=%d",q,j->kind==BOOKMARK_ARTIST?1:0);break;
 case BOOKMARK_ALBUM:case UNBOOKMARK_ALBUM:wsprintfW(p,L"/album/sub?id=%s&t=%d",q,j->kind==BOOKMARK_ALBUM?1:2);break;
 case NEW_LIST:
  if(!encodeQuery(q,j->encoded,LEN(j->encoded)))return 0;
  put(j->path,L"/playlist/create?privacy=10&name=");cat(j->path,j->encoded);break;
 case DELETE_LIST:wsprintfW(p,L"/playlist/delete?id=%s",q);break;
 case ADD_TO_LIST:case REMOVE_TRACK:
  if(!digits(j->other))return 0;
  wsprintfW(p,L"/playlist/tracks?op=%s&pid=%s&tracks=%s",j->kind==ADD_TO_LIST?L"add":L"del",j->other,q);break;
 case PLAYLOG:wsprintfW(p,L"/scrobble?id=%s&sourceid=0&time=%s",q,j->other);break;
 case FM_SKIP:wsprintfW(p,L"/fm_trash?id=%s",q);break;
 case SIGNIN:put(j->path,L"/daily_signin?type=0");break;
 default:return 0;
 }
 return 1;
}
static void authResult(Job *j,Str json){
 j->code=asInt(field(json,L"code"));
 switch(j->kind){
 case QKEY:prop(field(json,L"data"),"unikey",j->url);j->n=*j->url!=0&&len(j->url)<LEN(qrKey);break;
 case QIMAGE:{
  W *encoded=alloc(160000);if(!encoded)break;
  getString(field(field(json,L"data"),L"qrimg"),encoded,80000);
  if(prefix(encoded,L"data:image/png;base64,")){
   U size=65536;j->payload=alloc(size);
   if(j->payload&&CryptStringToBinaryW(encoded+22,0,1,j->payload,&size,0,0))j->n=size;
  }
  dispose(encoded);break;
 }
 case QCHECK:
  if(j->code==803){
   W *cookies=alloc(65536);if(!cookies)break;
   getString(field(json,L"cookie"),cookies,32768);
   j->n=makeSession(cookies,j->url,LEN(j->url));wipe(cookies,65536);dispose(cookies);
  }
  break;
 case PROFILE:{
  Str profile=field(json,L"profile");
  if(!profile)profile=field(field(json,L"data"),L"profile");
  prop(profile,"userId",j->other);prop(profile,"nickname",j->url);
  if(!*j->other)prop(field(json,L"account"),"id",j->other);
  j->n=digits(j->other);break;
 }
 default:j->n=j->code==200;break;
 }
}

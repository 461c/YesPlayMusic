// Private bookmarks, independent of the remote follow list.
typedef struct {W id[24],name[80];} Watch;
static Watch watches[64];
static int watchCount;
static void watchFile(W *f,int cap){str(f,baseDir,cap);add(f,cap,L"\\people.v1");}
static void loadWatches(void){
 W f[480];if(!*baseDir)return;watchFile(f,LEN(f));
 U bytes=readBytes(f,watches,sizeof watches);
 int n=bytes/sizeof(Watch);
 for(int i=0;i<n;i++)if(!watches[i].id[23]&&!watches[i].name[79]&&digits(watches[i].id)){
  if(watchCount!=i)watches[watchCount]=watches[i];
  watchCount++;
 }
}
static void storeWatches(void){
 if(!*baseDir)return;
 W path[480],part[480];watchFile(path,LEN(path));put(part,path);cat(part,L".part");
 H f=CreateFileW(part,0x40000000,0,0,2,0x80,0);if(f==BAD){toast(L"无法保存关注名单");return;}
 int ok=writeAll(f,watches,watchCount*sizeof(Watch));CloseHandle(f);
 if(!ok||!MoveFileExW(part,path,9))toast(L"无法保存关注名单");
}
static int watchAt(Str id){for(int i=0;i<watchCount;i++)if(eq(watches[i].id,id))return i;return -1;}
static void pinUser(Str id,Str name){
 if(!digits(id)||len(id)>=24)return;
 int i=watchAt(id);
 if(i<0){
  if(watchCount==LEN(watches)){toast(L"本机关注名单已满");return;}
  i=watchCount++;put(watches[i].id,id);
 }
 put(watches[i].name,*name?name:id);storeWatches();toast(L"已保存到本机关注，不影响云端");
}

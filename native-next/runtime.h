#ifdef WITH_RUNTIME
#include "payload.h"
H CreateJobObjectW(H,Str); int SetInformationJobObject(H,int,H,U);
int AssignProcessToJobObject(H,H); U ResumeThread(H); int TerminateProcess(H,U);
int CreateProcessW(Str,W*,H,H,int,U,H,Str,H,H);
U WaitForSingleObject(H,U); int GetExitCodeProcess(H,U*); void Sleep(U);
U GetModuleFileNameW(H,W*,U); U GetSystemDirectoryW(W*,U);
int SetFilePointerEx(H,L,L*,U); int SetEnvironmentVariableW(Str,Str);
int CryptAcquireContextW(H*,Str,Str,U,U); int CryptReleaseContext(H,U);
int CryptGenRandom(H,U,Byte*); int CryptCreateHash(H,U,H,U,H*);
int CryptHashData(H,Byte*,U,U); int CryptGetHashParam(H,U,Byte*,U*,U);
int CryptDestroyHash(H);int WinHttpAddRequestHeaders(H,Str,U,U);

static H runtimeJob,apiChild,starter,provider;
static W rootDir[320],nodeFile[360],serviceFile[360],archiveFile[360],readyFile[360],apiHeader[96];
static int managed=1,childPort;
static void hexText(W *out,Byte *data,int count){
 Str d=L"0123456789abcdef";
 for(int i=0;i<count;i++){*out++=d[data[i]>>4];*out++=d[data[i]&15];}
 *out=0;
}
// Only unpack the verified archive. Check both executable files on every launch.
static int verifyFile(Str file,Str expected,int extract){
 H in=CreateFileW(file,0x80000000,1,0,3,128,0),out=BAD,hash=0;
 if(in==BAD)return 0;
 Byte *buf=alloc(65536),digest[32];U size=32,n;W hex[65];int ok=0;
 if(!buf||!CryptCreateHash(provider,0x800c,0,0,&hash))goto done;
 if(extract){
  if(!SetFilePointerEx(in,-(L)PAYLOAD_SIZE,0,2))goto done;
  out=CreateFileW(archiveFile,0x40000000,0,0,2,128,0);
  if(out==BAD)goto done;
 }
 for(;;){
  if(!ReadFile(in,buf,65536,&n,0))goto done;
  if(!n)break;
  if(!CryptHashData(hash,buf,n,0)||(extract&&!writeAll(out,buf,n)))goto done;
 }
 if(!CryptGetHashParam(hash,2,digest,&size,0)||size!=32)goto done;
 hexText(hex,digest,32);ok=eq(hex,expected);
done:
 if(hash)CryptDestroyHash(hash);
 if(out!=BAD)CloseHandle(out);
 CloseHandle(in);dispose(buf);return ok;
}
static H spawnHelper(Str app,Str args){
 static W cmd[640];
 Q startup[13]={104};
 struct {H process,thread;U pid,tid;} pi;
 wsprintfW(cmd,L"\"%s\" %s",app,args);
 if(!CreateProcessW(app,cmd,0,0,0,0x08000004,0,rootDir,startup,&pi))return 0;
 if(!AssignProcessToJobObject(runtimeJob,pi.process)||ResumeThread(pi.thread)==0xffffffff){
  TerminateProcess(pi.process,1);CloseHandle(pi.process);pi.process=0;
 }
 CloseHandle(pi.thread);return pi.process;
}
static int validCache(void){
 return verifyFile(nodeFile,NODE_SHA,0)&&verifyFile(serviceFile,SERVICE_SHA,0);
}
static int unpack(void){
 static W self[1024],tar[320];
 U n=GetModuleFileNameW(0,self,LEN(self));if(!n||n>=LEN(self))return 0;
 n=GetSystemDirectoryW(tar,LEN(tar));if(!n||n>=LEN(tar)||!cat(tar,L"\\tar.exe"))return 0;
 if(!verifyFile(self,PAYLOAD_SHA,1)){DeleteFileW(archiveFile);return 0;}
 H proc=spawnHelper(tar,L"-xf api.gz");U code=1;
 if(proc){
  if(!WaitForSingleObject(proc,90000))GetExitCodeProcess(proc,&code);
  else TerminateProcess(proc,1);
  CloseHandle(proc);
 }
 DeleteFileW(archiveFile);
 return code==0&&validCache();
}
static U prepareAPI(H unused){
 (void)unused;
 Byte random[24];W token[49],suffix[13];
 if(!CryptGenRandom(provider,24,random))return 0;
 hexText(token,random,24);hexText(suffix,random,6);
 wsprintfW(apiHeader,L"X-YPM-Session: %s",token);
 wsprintfW(rootDir,L"%s\\" RUNTIME_DIR,baseDir);
 CreateDirectoryW(rootDir,0);
 wsprintfW(nodeFile,L"%s\\node.exe",rootDir);
 wsprintfW(serviceFile,L"%s\\api.cjs",rootDir);
 wsprintfW(archiveFile,L"%s\\api.gz",rootDir);
 wsprintfW(readyFile,L"%s\\ready-%s",rootDir,suffix);
 if(!validCache()&&!unpack())return 0;
 DeleteFileW(readyFile);
 SetEnvironmentVariableW(L"NODE_OPTIONS",0);SetEnvironmentVariableW(L"NODE_PATH",0);
 if(!SetEnvironmentVariableW(L"YPM_TOKEN",token))return 0;
 apiChild=spawnHelper(nodeFile,L"api.cjs");
 SetEnvironmentVariableW(L"YPM_TOKEN",0);
 if(!apiChild)return 0;
 for(int i=0;i<240&&WaitForSingleObject(apiChild,0)==258;i++){
  Byte b[6];U n=readBytes(readyFile,b,6);
  if(n>=4&&n<=5){
   int port=0;
   for(U j=0;j<n;j++){if(b[j]<'0'||b[j]>'9')return 0;port=10*port+b[j]-'0';}
   DeleteFileW(readyFile);
   if(port>=1024&&port<=65535){childPort=port;return 1;}
  }
  Sleep(50);
 }
 TerminateProcess(apiChild,1);return 0;
}
static void startAPI(void){
 W opt[8];GetPrivateProfileStringW(L"api",L"external",L"0",opt,8,prefsFile);
 if(eq(opt,L"1")){managed=0;return;}
 if(!*baseDir||len(baseDir)>210)return;
 Q limits[18]={0};limits[2]=0x2000; // JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE
 runtimeJob=CreateJobObjectW(0,0);
 if(runtimeJob&&SetInformationJobObject(runtimeJob,9,limits,sizeof limits)&&
    CryptAcquireContextW(&provider,0,0,24,0xf0000000))
  starter=CreateThread(0,0,prepareAPI,0,0,0);
}
static int apiStarting(void){return starter&&WaitForSingleObject(starter,0)==258;}
static int livePort(void){
 return starter&&!WaitForSingleObject(starter,0)&&childPort&&WaitForSingleObject(apiChild,0)==258?childPort:0;
}
static Str apiStatus(void){
 return apiStarting()?L"正在启动内置 API…":livePort()?L"内置 API 已连接":L"内置 API 启动失败，请检查系统 tar.exe 并重启";
}
#endif

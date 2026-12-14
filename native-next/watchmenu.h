static void people(void){
 if(!watchCount){toast(L"搜索用户并打开其歌单，然后点更多将其加入本机关注");return;}
 Str names[64];for(int i=0;i<watchCount;i++)names[i]=watches[i].name;
 int n=popup(names,watchCount);if(n<0)return;
 Str entries[]={L"查看歌单",L"一周听歌排行",L"关注列表",L"粉丝列表",L"以上方输入框文字为备注",L"上移",L"下移",L"移除本机关注"};
 int k=popup(entries,LEN(entries));if(k<0)return;
 if(k<4){
  int kinds[]={BY_USER,USER_HISTORY,FOLLOWING,FANS};
  put(viewUser,watches[n].name);page(kinds[k],watches[n].id);return;
 }
 if(k==4){
  GetWindowTextW(windowEdit,keyword,LEN(keyword));if(!*keyword){toast(L"请先在上方输入备注");return;}
  put(watches[n].name,keyword);
 }
 if(k==5||k==6){
  int swap=n+(k==5?-1:1);if(swap<0||swap>=watchCount)return;
  Watch old=watches[n];watches[n]=watches[swap];watches[swap]=old;
 }
 if(k==7){
  if(MessageBoxW(window,L"仅从本机关注名单移除该用户？",L"本机关注",0x124)!=6)return;
  watchCount--;for(int i=n;i<watchCount;i++)watches[i]=watches[i+1];
 }
 storeWatches();toast(L"已更新本机关注名单");
}

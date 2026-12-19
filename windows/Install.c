// VI-Bilingual Native 1.0 GUI three-mode subtitle builder. Windows x64.
// See BUILD.txt for resource and linker flags.
#define _WIN32_WINNT 0x0a00
#define WIN32_LEAN_AND_MEAN
#define UNICODE
#define _UNICODE
#include <windows.h>
#include <wchar.h>
#include <commdlg.h>
#include <commctrl.h>
#include <bcrypt.h>
#include <shellapi.h>
#include <process.h>
#include "resources.h"
static HWND window;
static void progress(int n){PostMessageW(window,WM_APP+1,n,0);}
#include "build.h"
#define W 2048
typedef wchar_t Path[W];
static Path home,runner,game,work,tool,mods,addon,plugin,stage,tmp,priorDir,priorPlug;
static int exists(const wchar_t *p){return GetFileAttributesW(p)!=INVALID_FILE_ATTRIBUTES;}
static int regular(const wchar_t *p){DWORD v=GetFileAttributesW(p);return v!=INVALID_FILE_ATTRIBUTES&&!(v&FILE_ATTRIBUTE_DIRECTORY);}
static int folder(const wchar_t *p){DWORD v=GetFileAttributesW(p);return v!=INVALID_FILE_ATTRIBUTES&&(v&FILE_ATTRIBUTE_DIRECTORY);}
static void join(wchar_t *dest,const wchar_t *base,const wchar_t *leaf){
 if(wcslen(base)+wcslen(leaf)+2>=W){puts("Path too long.");exit(1);}
 wcscpy(dest,base);wcscat(dest,L"\\");wcscat(dest,leaf);
}
static int contains(const wchar_t *dir,const wchar_t *leaf){Path path;join(path,dir,leaf);return regular(path);}
static void show(const wchar_t *p){char s[W*4];if(WideCharToMultiByte(CP_UTF8,0,p,-1,s,sizeof s,0,0))puts(s);}
static void parent(wchar_t *path){wchar_t *p=wcsrchr(path,L'\\');if(p)*p=0;}
static int gameok(const wchar_t *p){return contains(p,L"game_scarlett_master.exe")&&contains(p,L"data.rpf");}
static int write_new(const wchar_t *p,const void *data,DWORD n){
 HANDLE f=CreateFileW(p,GENERIC_WRITE,0,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);if(f==INVALID_HANDLE_VALUE)return 0;
 DWORD k;int ok=WriteFile(f,data,n,&k,NULL)&&k==n&&FlushFileBuffers(f);CloseHandle(f);
 if(!ok)DeleteFileW(p);
 return ok;
}
static int extract(const wchar_t *outer,const wchar_t *inner,const wchar_t *out){
 wchar_t cmd[W*5];Path names,exe,logfile;
 join(exe,game,L"game_scarlett_master.exe");join(names,work,L"empty.txt");join(logfile,home,L"Build_by_k7Ysh5A_41.log");
 int n=swprintf(cmd,W*5,L"\"%ls\" --names \"%ls\" --exe \"%ls\" extract \"%ls\\%ls/%ls.rpf\" -o \"%ls\"",tool,names,exe,game,outer,inner,out);
 if(n<=0||n>=W*5-1)return 0;
 SECURITY_ATTRIBUTES at={sizeof at,NULL,TRUE};
 HANDLE log=CreateFileW(logfile,FILE_APPEND_DATA,FILE_SHARE_READ,&at,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);
 if(log==INVALID_HANDLE_VALUE)return 0;
 HANDLE nullin=CreateFileW(L"NUL",GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,&at,OPEN_EXISTING,0,NULL);
 STARTUPINFOW si={0};PROCESS_INFORMATION pi={0};si.cb=sizeof si;si.dwFlags=STARTF_USESTDHANDLES;
 si.hStdOutput=log;si.hStdError=log;si.hStdInput=nullin;
 fflush(stdout);
 int ok=CreateProcessW(tool,cmd,NULL,NULL,TRUE,CREATE_NO_WINDOW,NULL,work,&si,&pi);
 CloseHandle(log);if(nullin!=INVALID_HANDLE_VALUE)CloseHandle(nullin);
 if(ok){
  DWORD code=1;WaitForSingleObject(pi.hProcess,INFINITE);ok=GetExitCodeProcess(pi.hProcess,&code)&&code==0;
  CloseHandle(pi.hProcess);CloseHandle(pi.hThread);
 }
 if(!ok)show(inner);
 return ok;
}
// Remove only our new working tree. Do not follow directory links.
static void clean(const wchar_t *p){
 Path mask,path;join(mask,p,L"*");WIN32_FIND_DATAW x;HANDLE h=FindFirstFileW(mask,&x);
 if(h!=INVALID_HANDLE_VALUE){
  do{
   if(!wcscmp(x.cFileName,L".")||!wcscmp(x.cFileName,L"..")||(x.dwFileAttributes&FILE_ATTRIBUTE_REPARSE_POINT))continue;
   join(path,p,x.cFileName);
   if(x.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY)clean(path);else DeleteFileW(path);
  }while(FindNextFileW(h,&x));FindClose(h);
 }
 RemoveDirectoryW(p);
}

#include "discover.h"
#include "Deploy.h"
static int generate(int story,int mode,int smsMode,int missionMode){
 if(!write_new(L"empty.txt","",0)||!CreateDirectoryW(L"plugins",NULL))return 0;
 Path plugins;join(plugins,work,L"plugins");SetEnvironmentVariableW(L"VICERPF_PLUGINS",plugins);
 Build a={0};a.mode=mode;if(!CreateDirectoryW(L"Overlay",NULL))return 0;
 a.sms.mode=smsMode;a.missionMode=missionMode;a.keepMission=!missionMode;
 a.keepSub=!mode;a.keepPhone=!smsMode;
 if(!carry(&a)){release(&a);return 0;}
 if(smsMode){
  progress(1);
  int ok=findPhone(&a.sms,0);
  if(!ok){
   if(a.sms.log)fclose(a.sms.log);
   release(&a);return 0;
  }
  if(a.sms.log)fprintf(a.sms.log,"subtitle_mode=%d sms_mode=%d\n",mode,smsMode);
  printf("已读短信记录 %zu 条，含 %zu 个非空回复字段。\n",a.sms.records,a.sms.choices);
 }
 const wchar_t *main=L"pack\\story000\\story000.rpf",*mini=L"pack\\minigame000\\minigame000.rpf";
 int gamepack=contains(game,mini);
 if(missionsOnly(&a)){story=gamepack=0;}else{
 progress(2);puts("读取本机对白编号 …");
 if(extract(L"data.rpf",L"audio/conversations",L"cue0"))conversations(&a,"cue0",0);
 if(story){
  if(extract(main,L"audio/conversations_story000",L"cue1"))conversations(&a,"cue1",0);
  else if(contains(game,L"audio.rpf")&&extract(L"audio.rpf",L"audio/conversations_story000",L"cue1alt"))conversations(&a,"cue1alt",0);
  const wchar_t *rest=L"pack\\story000_restofworld\\story000_restofworld.rpf";
  if(contains(game,rest)&&extract(rest,L"audio/conversations_story000_restofworld",L"cue2"))conversations(&a,"cue2",0);
 }
 if(gamepack&&extract(mini,L"audio/conversations_minigame000",L"cue3"))conversations(&a,"cue3",0);
 printf("Caption references = %zu\n",a.keys.n/4);
 }
 progress(3);puts("读取基础包的简体、繁体、英语并写入选定模式 …");
 int ok=extract(L"data.rpf",L"41ae4b784153eee6",L"bc")&&
   extract(L"data.rpf",L"0e8470e5b16f8949",L"bt")&&
   extract(L"data.rpf",L"8410e9bb60b98d7e",L"be")&&
   collect(&a,"bc/data.rpf/41ae4b784153eee6.rpf","bt/data.rpf/0e8470e5b16f8949.rpf","be/data.rpf/8410e9bb60b98d7e.rpf","Overlay");
 if(ok&&story){
  progress(4);puts("生成剧情字幕 …");
  size_t count=a.recognized,start=a.tables;a.domain=1;
  ok=extract(main,L"0405099303746447",L"sc")&&extract(main,L"05a2dcbe4c0a0b53",L"st")&&extract(main,L"4c1f373f979f756c",L"se")&&
   collect(&a,"sc/story000.rpf/0405099303746447.rpf","st/story000.rpf/05a2dcbe4c0a0b53.rpf","se/story000.rpf/4c1f373f979f756c.rpf","Overlay")&&(a.keepSub||a.recognized>count);
  
  printf("Story tables=%zu confirmed=%zu\n",a.tables-start,a.recognized-count);
 }
 if(ok&&gamepack){a.domain=2;
  progress(5);puts("检测到小游戏归档，正在查找字幕 …");
  if(extract(mini,L"21a665bd08f5a6f4",L"mc")&&extract(mini,L"d70d6650308e63ec",L"mt")&&extract(mini,L"01ef8ac24f7008a2",L"me")){
   ok=collect(&a,"mc/minigame000.rpf/21a665bd08f5a6f4.rpf","mt/minigame000.rpf/d70d6650308e63ec.rpf","me/minigame000.rpf/01ef8ac24f7008a2.rpf","Overlay");
  }else puts("小游戏三语资源不完整，继续安装基础和剧情字幕。");
 }
 if(a.sms.enabled){
  if(!phoneSummary(&a.sms)){puts("未能确认有效短信编号。请查看 PhoneCheck_by_k7Ysh5A_41.txt。原插件未改动。");ok=0;}
  if(a.sms.log){fprintf(a.sms.log,"table_check=%d\n",ok);fclose(a.sms.log);}
 }
 if(ok){
  progress(6);puts("校验文本表和说话人索引 …");
  ok=writeIndex(&a,"Overlay/tables.idx");
 }
 release(&a);
 if(!ok)puts("本机生成失败，请检查安装器旁的 Build_by_k7Ysh5A_41.log。原插件未改动。");
 return ok;
}

#include "Window.h"

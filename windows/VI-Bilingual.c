#define WIN32_LEAN_AND_MEAN

#include <windows.h>
#include <psapi.h>
#include <stdint.h>
#include <string.h>
#include <wchar.h>
#include "format.h"
static WCHAR dir[32768],logfile[32768];
static HANDLE logh=INVALID_HANDLE_VALUE;
static void note(const char *s){
 if(logh!=INVALID_HANDLE_VALUE){DWORD n;WriteFile(logh,s,(DWORD)strlen(s),&n,NULL);}
}
static int isBytes(BYTE *p,const BYTE *ref,size_t n){
 BYTE buf[64];SIZE_T done=0;
 return n<=sizeof(buf)&&ReadProcessMemory(GetCurrentProcess(),p,buf,n,&done)&&done==n&&!memcmp(buf,ref,n);
}
static BOOL bindGame(BYTE *site,const BYTE *expected,uintptr_t entry){
 DWORD old,ign;
 if(!VirtualProtect(site,16,PAGE_EXECUTE_READWRITE,&old))return FALSE;
 BYTE target[16]={0xff,0x25,0,0,0,0,0,0,0,0,0,0,0,0,0x90,0x90};
 memcpy(target+6,&entry,8);
 unsigned __int128 from,to;
 memcpy(&from,expected,16);memcpy(&to,target,16);
 BOOL ok=__sync_bool_compare_and_swap((unsigned __int128*)site,from,to);
 FlushInstructionCache(GetCurrentProcess(),site,16);
 VirtualProtect(site,16,old,&ign);return ok;
}
// VI-Bilingual for local, offline VODKA 1.0.2.1. Only activate on the matching image.
#include "sites.h"
static volatile LONG active,namedHit,bareHit,missing,englishHit,ccHit;
static volatile const DWORD *language;
static void once(volatile LONG *v,const char*s){if(!InterlockedExchange(v,1))note(s);}
static int sc_active(void){return active&&*language==0xb45136c5u;}
static const char *(*getSpeaker)(unsigned char_dummy,BYTE raw);
#define SAVED __attribute__((used))
#define THUNK __attribute__((used,naked,noinline))
SAVED static void *probe,*named_cont,*bare_cont;
THUNK static UINT nativeNamed(void *ctx,UINT span,const char*s,UINT id,UINT color){
 __asm__ volatile("pushq %r15\n pushq %r14\n pushq %r12\n pushq %rsi\n pushq %rdi\n pushq %rbp\n pushq %rbx\n"
 "movl $0x1830,%eax\n callq *probe(%rip)\n jmpq *named_cont(%rip)\n");
}
THUNK static UINT nativeBare(void *ctx,UINT span,const char*s){
 __asm__ volatile("pushq %r14\n pushq %rsi\n pushq %rdi\n pushq %rbp\n pushq %rbx\n subq $32,%rsp\n"
 "movq %r8,%r14\n movl %edx,%ebp\n movq %rcx,%rsi\n jmpq *bare_cont(%rip)\n");
}
#include "mount.h"
static UINT enqueue(void*ctx,UINT span,const char*line,UINT id,UINT color,int named){
 if(ctx&&sc_active()&&line&&*line){
  int names=named&&id&&id!=EMPTY_SPEAKER&&(((BYTE*)ctx)[0xe0]&1);
  int cc=((BYTE*)ctx)[0xe1]&1;
  Person who={0};
  if(names){
   const char*sc=getSpeaker(id,1);
   who=speaker(&indexDb,id,sc);
   if(!who.zh||(!who.en&&indexDb.h->mode!=3))once(&missing,"WARN unmatched speaker name; preserving available names only\r\n");
  }
  Str out={0};int r=renderNative(line,who,color,names,cc,indexDb.h->mode,&out);
  if(r==HIDE){once(&ccHit,"CC hidden by native option\r\n");return nativeBare(ctx,span,"~tone~ ~tone~");}
  if(r==REPLACE){
   if(names&&who.zh){
    once(&namedHit,"MATCH native speaker ID and color\r\n");
    if(indexDb.h->mode!=3&&who.en&&strstr(out.s,"~n~"))once(&englishHit,"MATCH English speaker line\r\n");
   }else once(&bareHit,"MATCH no speaker prefix requested\r\n");
   return nativeBare(ctx,span,out.s);
  }
 }
 return named?nativeNamed(ctx,span,line,id,color):nativeBare(ctx,span,line);
}
static UINT namedQueue(void *ctx,UINT span,const char*s,UINT id,UINT color){return enqueue(ctx,span,s,id,color,1);}
static UINT bareQueue(void *ctx,UINT span,const char*s){return enqueue(ctx,span,s,0,0,0);}
#define VALIDATE(x) isBytes(base+0x##x,site##x,sizeof(site##x))
static int arm(BYTE *base){
 if(!VALIDATE(27f7800))return 0;
 if(!VALIDATE(27f78e0)||!VALIDATE(27f76f0)||!VALIDATE(4ffef0)||!VALIDATE(4ffe10)||!VALIDATE(27f7929)||!VALIDATE(27f7977)||!VALIDATE(10fbf80)||!VALIDATE(3758453)){
  note("STOP game version or another text plugin already loaded\r\n");return 1;
 }
 language=(const DWORD*)(base+0xab444e0);
 getSpeaker=(const char*(*)(unsigned,BYTE))(base+0x10fbf80);
 probe=base+0x5647140;named_cont=base+0x27f78f4;bare_cont=base+0x27f7702;
 image=base;store_self=base+0xab44380;table_cont=base+0x4fff00;
 if((indexDb.h->mode&&(!bindGame(base+0x27f76f0,site27f76f0,(uintptr_t)bareQueue)||
    !bindGame(base+0x27f78e0,site27f78e0,(uintptr_t)namedQueue)))||
    !bindGame(base+0x4ffef0,site4ffef0,(uintptr_t)readTable)){
  note("STOP subtitle routing inactive; original text retained\r\n");return 1;
 }
 InterlockedExchange(&active,1);note(!indexDb.h->mode?"READY phone tables only\r\n":"READY native table + subtitle formatting 3/3 | language = Simplified Chinese\r\n");return 1;
}
static DWORD WINAPI start(void *module){
 DWORD len=GetModuleFileNameW((HMODULE)module,dir,32768);
 if(!len||len>32600)return 0;
 WCHAR *slash=wcsrchr(dir,L'\\');if(!slash)return 0;slash[1]=0;
 wcscpy(logfile,dir);wcscat(logfile,L"VI-Bilingual_by_k7Ysh5A_41.log");
 logh=CreateFileW(logfile,GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_DELETE,NULL,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);
 note("VI-Bilingual Native 0.6.4 by_k7Ysh5A_41 / VODKA x64 / SC subtitles\r\n");
 if(!load_config(slash+1))return 0;
 HMODULE pinned;
 if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_PIN,(LPCWSTR)module,&pinned))return 0;
 ULONGLONG until=GetTickCount64()+180000;
 HMODULE modules[1024];DWORD bytes=0;
 do{
  if(K32EnumProcessModules(GetCurrentProcess(),modules,sizeof modules,&bytes)){
   for(unsigned i=0;i<bytes/sizeof(HMODULE)&&i<1024;i++){
    MODULEINFO mi;
    if(!K32GetModuleInformation(GetCurrentProcess(),modules[i],&mi,sizeof mi)||mi.SizeOfImage<0xab44500)continue;
    WCHAR name[260];
    DWORD l=K32GetModuleBaseNameW(GetCurrentProcess(),modules[i],name,260);
    if(!l||l>=260)continue;
    if(!wcsstr(name,L"-image-") && _wcsicmp(name,L"game_scarlett_master.exe"))continue;
    if(arm(mi.lpBaseOfDll))return 0;
   }
  }
  Sleep(25);
 }while(GetTickCount64()<until);
 note("STOP compatible title image not found\r\n");
 return 0;
}
BOOL WINAPI DllMain(HINSTANCE h,DWORD why,LPVOID reserved){
 if(why==DLL_PROCESS_ATTACH){
  HANDLE t=CreateThread(NULL,0,start,h,0,NULL);if(t)CloseHandle(t);
 }
 return TRUE;
}

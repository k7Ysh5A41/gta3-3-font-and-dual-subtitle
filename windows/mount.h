#pragma once
static BYTE*image;
static int safeRead(void*out,const void*p,size_t n){
 SIZE_T got;return p&&ReadProcessMemory(GetCurrentProcess(),p,out,n,&got)&&got==n;
}
static int validType(const void*vt){
 uintptr_t r=(uintptr_t)vt-(uintptr_t)image;
 return r>=0x5f41000&&r<0x67e2000;
}
#include "mirror.h"
static Index indexDb;
static Overlay*mounted;
static SRWLOCK mountLock=SRWLOCK_INIT;
typedef struct{
 const Root*original,*replacement;const Block*blocks;
 U32 groups,count,idx;U64 tag,first;
} Binding;
static Binding records[8192];
static volatile LONG warned,skipped,attempts,seen;
static Buf readAsset(const wchar_t*file,U32 limit){
 HANDLE h=CreateFileW(file,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
 Buf b={0};
 if(h==INVALID_HANDLE_VALUE)return b;
 LARGE_INTEGER sz;DWORD n=0;
 if(GetFileSizeEx(h,&sz)&&sz.QuadPart>0&&sz.QuadPart<=limit){
  b.ptr=malloc((size_t)sz.QuadPart);
  if(b.ptr&&ReadFile(h,b.ptr,(DWORD)sz.QuadPart,&n,NULL)&&n==sz.QuadPart)b.n=n;
  else{free(b.ptr);b.ptr=NULL;}
 }
 CloseHandle(h);return b;
}
static int load_config(WCHAR *leaf){
 wcscpy(leaf,L"VI-Texts_by_k7Ysh5A_41\\tables.idx");
 Buf file=readAsset(dir,128u<<20);*leaf=0;
 if(!unpack(&indexDb,file.ptr,file.n)){
  free(file.ptr);note("STOP VI-Texts_by_k7Ysh5A_41/tables.idx missing or damaged\r\n");return 0;
 }
 mounted=calloc(indexDb.h->files,sizeof(Overlay));
 if(!mounted)return 0;
 char info[144];
 snprintf(info,sizeof info,"MODE %u | tables=%u edits=%u names=%u\r\n",indexDb.h->mode,indexDb.h->files,indexDb.h->edits,indexDb.h->names);
 note(info);return 1;
}
static const Root*getOverlay(const Root*r){
 U64 sum;
 if(!signature(r,&sum)){
  once(&warned,"SKIP unrecognized native table layout\r\n");return r;
 }
 int picked=0;
 for(U32 k=lowerFile(&indexDb,sum);k<indexDb.h->files&&indexDb.f[k].sig==sum;k++){
  const FileDesc*f=indexDb.f+k;
  if(f->labels!=r->entries)continue;
  picked=1;
  Overlay*o=mounted+k;
  if(o->root.blocks){
   // A recycled handle can have the same IDs with a different source. Recheck
   // all edited slots once on that new binding, not during normal lookups.
   U32 good=0;
   for(U32 h=0;h<r->groups;h++)for(int j=0;j<16;j++){
    if(r->blocks[h].ctrl[j]&128)continue;
    const Slot*row=r->blocks[h].slot+j;
    const Change*x=bsearch(&row->id,indexDb.c+f->first,f->count,sizeof(Change),keycmp);
    if(!x)continue;
    Value v;char original[CAP];const char*src=(const char*)o->backing.ptr+x->src;
    size_t len=strlen(src)+1;
    if(safeRead(&v,row->value,sizeof v)&&validType(v.vt)&&safeRead(original,v.s,len)&&!memcmp(src,original,len))good++;
   }
   if(good==f->count)return &o->root;
   continue;
  }
  WCHAR name[32768];size_t len;wcscpy(name,dir);
  wcscat(name,L"VI-Texts_by_k7Ysh5A_41\\");len=wcslen(name);
  name[len++]=L'0'+f->domain;name[len++]=L'_';
  for(int i=0;i<16;i++)name[len++]=(WCHAR)(unsigned char)f->stem[i];
  wcscpy(name+len,L".zldbmt");
  Buf b=readAsset(name,f->length);
  if(makeOverlay(&indexDb,f,b,r,o)){
   LONG total=InterlockedIncrement(&seen);
   char info[140];snprintf(info,sizeof info,"MOUNT %u_%.16s.zldbmt | replaced=%u total=%ld\r\n",f->domain,f->stem,f->count,total);note(info);
   return &o->root;
  }
  free(b.ptr);
 }
 if(picked&&InterlockedIncrement(&skipped)<=12){
  char log[160];snprintf(log,sizeof log,"SKIP source, type or image mismatch | labels=%u signature=%016llx\r\n",r->entries,(unsigned long long)sum);note(log);
 }
 return r;
}
SAVED static void *store_self,*table_cont;
THUNK static const Root*nativeTable(UINT idx){
 __asm__ volatile("pushq %rsi\n subq $32,%rsp\n movl %ecx,%esi\n movq store_self(%rip),%rcx\n movl %esi,%edx\n jmpq *table_cont(%rip)\n");
}
// One external table per SC source table. Cache on table identity, never subtitle text.
// No mutable references are stored in the game's database, even while unloading.
static const Root*readTable(UINT idx){
 const Root*r=nativeTable(idx);
 if(!sc_active()||!r)return r;
 once(&attempts,"SC native table reader active\r\n");
 if(!plausible(r)){
  once(&warned,"SKIP unexpected or empty native table\r\n");return r;
 }
 const Block*b=r->blocks;
 U64 tag=u64(b->ctrl),first=u64(b->slot);
 Binding*p=records+(mix(idx)&(COUNT(records)-1));
 AcquireSRWLockShared(&mountLock);
 int hit=p->original==r&&p->idx==idx&&p->blocks==b&&p->count==r->entries&&p->groups==r->groups&&p->tag==tag&&p->first==first;
 const Root*res=p->replacement;
 ReleaseSRWLockShared(&mountLock);
 if(hit)return res;
 AcquireSRWLockExclusive(&mountLock);
 res=getOverlay(r);
 *p=(Binding){r,res,b,r->groups,r->entries,idx,tag,first};
 ReleaseSRWLockExclusive(&mountLock);
 return res;
}

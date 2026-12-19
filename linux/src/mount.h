static int validType(const void*vt){
 uintptr_t r=(uintptr_t)vt-(uintptr_t)image;
 return r>=0x5f41000&&r<0x67e2000;
}
#include "mirror.h"
static Index indexDb;
static Overlay*mounted;
static pthread_rwlock_t mountLock=PTHREAD_RWLOCK_INITIALIZER;
typedef struct{
 const Root*original,*replacement;const Block*blocks;
 U32 groups,count,idx;U64 tag,first;
} Binding;
static Binding records[8192];
static volatile LONG warned,skipped,attempts,seen;
static int load_config(void){
 Buf file=readAsset("VI-Texts_by_k7Ysh5A_41/tables.idx",128u<<20);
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
  char name[128];snprintf(name,sizeof name,"VI-Texts_by_k7Ysh5A_41/%u_%.16s.zldbmt",f->domain,f->stem);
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
static const Root*readTable(UINT idx,const Root*r){
 if(!sc_active()||!r)return r;
 once(&attempts,"SC native table reader active\r\n");
 if(!plausible(r)){
  once(&warned,"SKIP unexpected or empty native table\r\n");return r;
 }
 const Block*b=r->blocks;
 U64 tag=u64(b->ctrl),first=u64(b->slot);
 Binding*p=records+(mix(idx)&(COUNT(records)-1));
 pthread_rwlock_rdlock(&mountLock);
 int hit=p->original==r&&p->idx==idx&&p->blocks==b&&p->count==r->entries&&p->groups==r->groups&&p->tag==tag&&p->first==first;
 const Root*res=p->replacement;
 pthread_rwlock_unlock(&mountLock);
 if(hit)return res;
 pthread_rwlock_wrlock(&mountLock);
 res=getOverlay(r);
 *p=(Binding){r,res,b,r->groups,r->entries,idx,tag,first};
 pthread_rwlock_unlock(&mountLock);
 return res;
}

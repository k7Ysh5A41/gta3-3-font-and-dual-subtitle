#include "port.h"
#include "format.h"
#include "sites.h"
#define InterlockedIncrement(x) __atomic_add_fetch(x,1,__ATOMIC_RELAXED)
static int sc_active(void){return *(volatile uint32_t*)(image+0xab444e0)==0xb45136c5u;}
#include "mount.h"
static void tableAfter(uintptr_t user,pengvin_regs_t*r){
 const Root*t=(void*)r->rax;
 r->rax=(uintptr_t)readTable((unsigned)(r->rax>>4),t);
}
static void subtitle(uintptr_t named,pengvin_regs_t*r){
 const char*line=(void*)r->r8;BYTE*ctx=(void*)r->rcx;
 if(!ctx||!sc_active()||!line||!*line)return;
 unsigned id=named?(unsigned)r->r9:0,color=named?u32((void*)(r->rsp+40)):0;
 int names=id&&id!=EMPTY_SPEAKER&&(ctx[0xe0]&1);
 Person who={0};
 if(names){
  const char*(MS *lookup)(unsigned,BYTE)=(void*)(image+0x10fbf80);
  who=speaker(&indexDb,id,lookup(id,1));
 }
 static _Thread_local Str ring[4];static _Thread_local unsigned pos;
 Str*out=ring+(pos++%4);memset(out,0,sizeof *out);
 int action=renderNative(line,who,color,names,ctx[0xe1]&1,indexDb.h->mode,out);
 if(action==REPLACE||action==HIDE){
  r->r8=(uintptr_t)(action==HIDE?"~tone~ ~tone~":out->s);
  if(named)r->r9=0;
  static LONG hit;once(&hit,"MATCH subtitles\n");
 }
}
ENTRY{
 if(!init(h,c)||!load_config())return false;
 if((indexDb.h->mode&&(memcmp(image+0x10fbf80,site10fbf80,sizeof site10fbf80)||
 !HOOK(0x27f76f0,site27f76f0,6,subtitle,NULL,0)||!HOOK(0x27f78e0,site27f78e0,6,subtitle,NULL,1)))||
 !HOOK(0x4ffef0,site4ffef0,5,NULL,tableAfter,0)){
 note("STOP incompatible build or hooks\n");return false;}
 note("STAGED text tables | Simplified Chinese\n");return true;
}
// Installer check, separate process, before replacing an existing package.
__attribute__((visibility("default"))) int verify_tables(const char*folder){
 if(strlen(folder)>=sizeof dir)return 0;
 strcpy(dir,folder);
 Buf b=readAsset("VI-Texts_by_k7Ysh5A_41/tables.idx",128u<<20);
 Index db={0};int ok=unpack(&db,b.ptr,b.n);
 for(unsigned k=0;ok&&k<db.h->files;k++){
  const FileDesc*f=db.f+k;
  char name[128];snprintf(name,sizeof name,"VI-Texts_by_k7Ysh5A_41/%u_%.16s.zldbmt",f->domain,f->stem);
  Buf entry=readAsset(name,f->length);ok=validImage(&db,f,entry.ptr,entry.n);free(entry.ptr);
  if(!ok)fprintf(stderr,"Invalid %s\n",name);
 }
 free(b.ptr);return ok;
}

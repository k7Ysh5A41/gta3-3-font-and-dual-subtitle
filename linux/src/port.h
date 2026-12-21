#define _GNU_SOURCE
#include "pengvin_mod.h"
#include "common.h"
#include "table.h"
#include <pthread.h>
#include <unistd.h>
#include <sys/uio.h>
typedef uint8_t BYTE;
typedef unsigned UINT;
typedef long LONG;
#define MS __attribute__((ms_abi))
#define ENTRY __attribute__((visibility("default"))) bool pengvin_mod_entry(const pengvin_host_api_t*h,pengvin_mod_callbacks_t*c)
static BYTE*image;
static pengvin_memory_api_t memory;
static char dir[4096],logname[4200];
static void note(const char*s){
 FILE*f=fopen(logname,"a");if(f){fprintf(f,"%s",s);fclose(f);}
}
static void once(volatile LONG*x,const char*s){if(!__atomic_exchange_n(x,1,__ATOMIC_RELAXED))note(s);}
static int init(const pengvin_host_api_t*h,pengvin_mod_callbacks_t*c){
 if(!h||!c||h->abi_version!=1||h->size<offsetof(pengvin_host_api_t,mod_dir)+16||!h->mod_dir.len||h->mod_dir.len>=sizeof dir||!h->hooks.stage_entry)return 0;
 memcpy(dir,h->mod_dir.data,h->mod_dir.len);dir[h->mod_dir.len]=0;
 snprintf(logname,sizeof logname,"%s/PengVIn-VI.log",dir);
 FILE*f=fopen(logname,"w");if(f)fclose(f);
 note("VI Bilingual / FontMap 1.1 · PengVIn\n");
 memory=h->memory;if(!memory.read)return 0;
 c->size=sizeof *c;image=(BYTE*)h->title_base;
 if(!image||h->title_image_size<0xab44500){note("STOP image size\n");return 0;}
 return 1;
}
static Buf readAsset(const char*s,size_t limit){
 char path[4400];snprintf(path,sizeof path,"%s/%s",dir,s);
 struct stat st;if(stat(path,&st)||!S_ISREG(st.st_mode)||st.st_size<=0||(size_t)st.st_size>limit)return (Buf){0};
 return readbuf(path);
}
static int safeRead(void*out,const void*p,size_t n){
 return p&&memory.read((uintptr_t)p,out,n);
}
#define HOOK(offset,bytes,len,pre,post,id) h->hooks.stage_entry(h->hooks.ctx,h->title_base+(offset),bytes,len,pre,post,id,NULL)

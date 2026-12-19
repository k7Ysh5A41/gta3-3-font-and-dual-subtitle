#include "port.h"
#include "styles.h"
#include <openssl/sha.h>
static Buf gfx,lang,styles;
static int hashIs(const void*p,size_t n,const char*hex){
 BYTE digest[32];char value[65];if(!SHA256(p,n,digest))return 0;
 for(int i=0;i<32;i++)snprintf(value+2*i,3,"%02x",digest[i]);
 return !strcmp(value,hex);
}
static int writable(BYTE*p,size_t n){
 FILE*f=fopen("/proc/self/maps","r");if(!f)return 0;
 char row[512],mode[5];unsigned long a,b;int ok=0;
 while(fgets(row,sizeof row,f))if(sscanf(row,"%lx-%lx %4s",&a,&b,mode)==3&&a<=(uintptr_t)p&&b>=(uintptr_t)p+n&&mode[1]=='w'){ok=1;break;}
 fclose(f);return ok;
}
#define STANDARD "20fd6cfe2a3122436a2698b62eb82da2761b23f5853ca423e43e1cfab377e9d4"
#define SHADOW "b191065a2459d48d3908882c8476aceaab172b6bf2a545298d19578bf975e93d"
static void sheets(uintptr_t user,pengvin_regs_t*r){
 BYTE*p=(void*)r->rdx;unsigned n=r->r8;
 if(!p)return;
 if(n==lang.n&&!memcmp(p,lang.ptr,32)&&fnv(p,n)==0xa9ab763c80341c69ULL&&writable(p+0x658,16)){
  memcpy(p+0x658,lang.ptr+0x658,16);note("MATCH language_sheets\n");
 }else if(n==styles.n&&!memcmp(p,styles.ptr,32)&&writable(p,n)){
  if(!hashIs(p,n,"b81b211e179ebdc1381a5039e92c3f3eb7c5a340156c87448e0459ee1db2bcc9")&&
     !hashIs(p,n,STANDARD)&&!hashIs(p,n,"8390a19682a7fa06ee282d358d1aa79939d7948ceca64be35b7409b24270f700")&&!hashIs(p,n,SHADOW)){
   note("SKIP styles checksum\n");return;
  }
  for(int i=0;i<COUNT(offsets);i++)p[offsets[i]]=styles.ptr[offsets[i]];
  note("MATCH styles_catalog\n");
 }
}
typedef struct{void**vt;uint64_t reserved;void*name;BYTE*data;unsigned length,pos;BYTE active;} Stream;
_Static_assert(sizeof(Stream)==48,"stream");
static void(MS *nameInit)(void*,const char*);
static void font(uintptr_t user,pengvin_regs_t*r){
 if((unsigned)r->rax!=0x64cbda||(unsigned)r->r12!=0x2a584647||!r->rdi||!r->rsi||u32((void*)(r->rdi+0x270)))return;
 Stream*s=(void*)r->rsi;void**v=s->vt;void**mem=(void*)(image+0x6638c00);
 if(!v||!v[4]||!v[10]||!v[14])return;
 int(MS *tell)(void*)=v[4];if(tell(s)!=8)return;
 if(v==mem){
  if(!s->data||s->length<127||memcmp(s->data+8,gfx.ptr+8,119))return;
 }else{
  int(MS *seek)(void*,int,int)=v[14];int(MS *readPart)(void*,void*,int)=v[10];
  BYTE buf[119];if(seek(s,8,0)<0||tell(s)!=8)return;
  int got=readPart(s,buf,119);seek(s,8,0);int pos=tell(s);
  if(pos!=8&&pos>=0)seek(s,8-pos,1);
  if(tell(s)!=8||got!=119||memcmp(buf,gfx.ptr+8,119)){note("SKIP stream signature or position\n");return;}
 }
 void***heap=*(void****)(image+0xabcc310);if(!heap||!*heap||!(*heap)[10])return;
 void*(MS *allocate)(void*,size_t,void*)=(*heap)[10];
 const char*(MS *getName)(void*)=v[1];const char*name=getName?getName(s):NULL;
 Stream*t=allocate(heap,sizeof(Stream),NULL);if(!t)return;
 memset(t,0,sizeof *t);t->vt=mem;
 nameInit(&t->name,name&&*name?name:"gfxfontlib_chinese_simplified.gfx");
 t->data=gfx.ptr;t->length=gfx.n;t->pos=8;t->active=1;
 r->rsi=(uintptr_t)t;r->rax=t->length;note("MATCH Chinese font stream\n");
}
ENTRY{
 if(!init(h,c)||h->title_image_size<0xabcc318)return false;
 nameInit=(void*)(image+0xd074e0);
 void**v=(void*)(image+0x6638c00);
 if(v[0]!=image+0x459f960||v[1]!=image+0x459f9c0||v[4]!=image+0x221b6b0||v[10]!=image+0x459f9f0||v[14]!=image+0x459fa70){
  note("STOP incompatible memory stream\n");return false;
 }
 gfx=readAsset("gfxfontlib_chinese_simplified.gfx",81724132);
 lang=readAsset("language_sheets.zmt",18936);
 styles=readAsset("styles_catalog.zmt",595480);
 if(gfx.n!=81724132||lang.n!=18936||styles.n!=595480||
 !hashIs(gfx.ptr,gfx.n,"bb94e8e0946448fdcd1636b02382080e351c9cee8f8035d57fa8531720b09efa")||
 !hashIs(lang.ptr,lang.n,"49d4b4920a54f24e77c9beb929e44f073f6c466eb38514ac5e3c210aad5c5f21")||
 (!hashIs(styles.ptr,styles.n,SHADOW)&&!hashIs(styles.ptr,styles.n,STANDARD))){
  note("STOP resource mismatch\n");goto fail;
 }
 static const BYTE z[]={0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54};
 static const BYTE g[]={0x44,0x89,0xe2,0x44,0x89,0xe1};
 if(memcmp(image+0x1b936a0,"\x8b\x03",2)||!HOOK(0x407e700,z,8,sheets,NULL,0)||!HOOK(0x1b936a2,g,6,font,NULL,0)){
  note("STOP incompatible build or hooks\n");goto fail;
 }
 note("STAGED font + styles\n");return true;
fail: free(gfx.ptr);free(lang.ptr);free(styles.ptr);return false;
}

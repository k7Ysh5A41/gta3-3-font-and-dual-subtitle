#pragma once
#include "asset.h"
// Read-only metadata layout of single-player 1.0.2.1. Never write a reference
// into the game's registered assets. The caller retains native hash lookup.
typedef struct{const void*vt;const char*s;} Value;
typedef struct{U32 id,zero;const Value*value;} Slot;
typedef struct{U8 ctrl[16];Slot slot[16];} Block;
typedef struct{U32 groups,entries;const Block*blocks;} Root;
_Static_assert(sizeof(Value)==16&&sizeof(Block)==272&&sizeof(Root)==16,"metadata layout");
typedef struct{Root root;Value*v;Buf backing;} Overlay;
static int plausible(const Root*r){
 return r&&r->groups&&r->groups<=131072&&!(r->groups&(r->groups-1))&&
  r->blocks&&!((uintptr_t)r->blocks&15)&&r->entries&&r->entries<=16*r->groups;
}
static int signature(const Root*r,U64*res){
 if(!plausible(r))return 0;
 U32 count=0;U64 sum=0;
 for(U32 i=0;i<r->groups;i++)for(int j=0;j<16;j++){
  const Block*g=r->blocks+i;if(g->ctrl[j]&128)continue;
  const Slot*k=g->slot+j;
  if(g->ctrl[j]!=(k->id&127)||k->zero||!k->value)return 0;
  count++;sum+=mix(k->id);
 }
 *res=sum;return count==r->entries;
}
static U32 lowerFile(const Index*d,U64 sum){
 U32 l=0,r=d->h->files;
 while(l<r){U32 m=(l+r)/2;if(d->f[m].sig<sum)l=m+1;else r=m;}
 return l;
}
// Validate each original label, including values we do not edit. Preserve the
// native value type and all bucket positions. Each string points into the new
// native image, never the lifetime-limited game allocation.
static int makeOverlay(const Index*d,const FileDesc*f,Buf file,const Root*r,Overlay*out){
 if(!plausible(r)||r->entries!=f->labels||!validImage(d,f,file.ptr,file.n))return 0;
 Tab t={.raw=file};Block*b=NULL;Value*v=NULL;int ok=0;
 if(!decodeTable(&t)||t.n!=f->labels)goto done;
 b=malloc(sizeof(Block)*r->groups);v=calloc(r->entries,sizeof(Value));
 if(!b||!v||((uintptr_t)b&15))goto done;
 memcpy(b,r->blocks,sizeof(Block)*r->groups);
 U32 count=0,changed=0;
 const Change*list=d->c+f->first;
 for(U32 i=0;i<r->groups;i++)for(int j=0;j<16;j++){
  if(b[i].ctrl[j]&128)continue;
  Slot*k=b[i].slot+j;
  const Row*y=bsearch(&k->id,t.row,t.n,sizeof(Row),keycmp);
  if(!y||count>=r->entries)goto done;
  const Change*c=bsearch(&k->id,list,f->count,sizeof(Change),keycmp);
  const char*src=y->s;
  if(c){
   if(y->s!=(char*)file.ptr+c->dst)goto done;
   src=(char*)file.ptr+c->src;changed++;
  }
  Value val;
  if(!safeRead(&val,k->value,sizeof val)||!validType(val.vt))goto done;
  size_t n=strlen(src);char test[CAP];
  if(!val.s){if(n)goto done;}
  else if(n>=CAP||!safeRead(test,val.s,n+1)||memcmp(src,test,n+1))goto done;
  v[count]=(Value){val.vt,y->s};k->value=v+count++;
 }
 if(count!=r->entries||changed!=f->count)goto done;
 *out=(Overlay){{r->groups,r->entries,b},v,file};ok=1;
done:
 if(!ok){free(b);free(v);}
 free(t.row);return ok;
}

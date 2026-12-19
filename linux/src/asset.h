#pragma once
#include "common.h"
#include "table.h"
typedef U32 Key;
#define LIMIT_FILE (32u<<20)
#define MAGIC "VIZDB601"
#define SEP "~s~~n~~s~"
#define EMPTY_SPEAKER 0x3adb3357u
// Only descriptors, byte offsets and speaker translations are in the index.
// The subtitle text is read from an external native .zldbmt.
typedef struct {char magic[8];U32 mode,files,edits,names,pool,reserved;U64 checksum;} Header;
typedef struct {U64 sig,check;U32 length,labels,first,count,domain,unused;char stem[16];} FileDesc;
typedef struct {U32 id,src,dst;} Change;
typedef struct {U32 id,sc,zh,en;} Name;
typedef struct {const Header*h;const FileDesc*f;const Change*c;const Name*n;const char*pool;} Index;
_Static_assert(sizeof(Header)==40&&sizeof(FileDesc)==56&&sizeof(Change)==12&&sizeof(Name)==16,"packing");
static U64 mix(U32 k){
 U64 v=(U64)k+0x9e3779b97f4a7c15ULL;
 v=(v^(v>>30))*0xbf58476d1ce4e5b9ULL;v=(v^(v>>27))*0x94d049bb133111ebULL;
 return v^(v>>31);
}
static int byfile(const void*l,const void*r){
 U64 a=u64(l),b=u64(r);return (a>b)-(a<b);
}
static int unpack(Index*out,const void*data,size_t bytes){
 const Header*h=data;
 if(!data||bytes<sizeof(*h)||memcmp(h->magic,MAGIC,8)||h->mode>3||(!h->mode&&h->reserved!=0x604)||
    !h->files||!h->edits||!h->pool||h->files>20000||
    sizeof(*h)+(size_t)h->files*sizeof(FileDesc)+(size_t)h->edits*sizeof(Change)+(size_t)h->names*sizeof(Name)+h->pool!=bytes||
    fnv(h+1,bytes-sizeof(*h))!=h->checksum)return 0;
 const FileDesc*f=(const FileDesc*)(h+1);const Change*c=(const Change*)(f+h->files);
 const Name*n=(const Name*)(c+h->edits);const char*pool=(const char*)(n+h->names);
 if(*pool||pool[h->pool-1])return 0;
 for(U32 i=0;i<h->files;i++){
  const FileDesc*t=f+i;
  if((i&&f[i-1].sig>t->sig)||!t->count||!t->labels||t->labels>1000000||t->domain>2||
     t->length<96||t->length>LIMIT_FILE||t->first>h->edits||t->count>h->edits-t->first)return 0;
  for(int k=0;k<16;k++)if(!isxdigit((unsigned char)t->stem[k]))return 0;
  const Change*a=c+t->first;
  for(U32 k=0;k<t->count;k++)if(a[k].src>=t->length||a[k].dst>=t->length||(k&&a[k-1].id>=a[k].id))return 0;
 }
 for(U32 i=0;i<h->names;i++)
  if((i&&n[i-1].id>n[i].id)||n[i].sc>=h->pool||n[i].zh>=h->pool||n[i].en>=h->pool)return 0;
 *out=(Index){h,f,c,n,pool};return 1;
}
static int validImage(const Index*db,const FileDesc*f,const U8*b,size_t size){
 if(!b||size!=f->length||fnv(b,size)!=f->check||memcmp(b+16,"0DRP\x7a\0\0\0",8))return 0;
 for(U32 k=0;k<f->count;k++){
  const Change*c=db->c+f->first+k;
  const char*x=(const char*)b+c->src,*y=(const char*)b+c->dst;
  if(!*x||!*y||!memchr(x,0,size-c->src)||!memchr(y,0,size-c->dst)||strlen(x)>=CAP||strlen(y)>=CAP)return 0;
 }
 return 1;
}

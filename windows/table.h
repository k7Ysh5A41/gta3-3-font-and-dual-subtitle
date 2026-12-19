#pragma once
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <ctype.h>
#include <sys/stat.h>

typedef uint8_t U8;
typedef uint32_t U32;
typedef uint64_t U64;
typedef struct {U8 *ptr; size_t n;} Buf;
typedef struct {U32 id; char *s;size_t link;} Row;
typedef struct {Buf raw; Row *row; size_t n;} Tab;
static U32 u32(const void *p){U32 v;memcpy(&v,p,4);return v;}
static U64 u64(const void *p){U64 v;memcpy(&v,p,8);return v;}
static int keycmp(const void *x,const void *y){const U32 a=u32(x),b=u32(y);return (a>b)-(a<b);}
static Buf readbuf(const char *p){
 FILE *f=fopen(p,"rb");if(!f)return (Buf){0};
 if(fseek(f,0,SEEK_END)){fclose(f);return (Buf){0};}
 long n=ftell(f);rewind(f);
 if(n<=0||n>1024*1024*1024){fclose(f);return (Buf){0};}
 U8 *b=malloc(n);if(!b||fread(b,1,n,f)!=(size_t)n){free(b);b=NULL;}
 fclose(f);return (Buf){b,b?(size_t)n:0};
}
static void droptab(Tab *a){free(a->raw.ptr);free(a->row);*a=(Tab){0};}
static int decodeTable(Tab *a){
 U8 *b=a->raw.ptr;size_t n=a->raw.n;
 if(n<0x50||memcmp(b+16,"0DRP\x7a\0\0\0",8))return 0;
 U64 d=u64(b+0x38)-0x50000000ull;
 unsigned cnt=u32(b+0x4c)&65535u;
 if(cnt<4||cnt>=64||d>n||cnt*16>n-d)return 0;
 Buf pages[64],groups={0},values={0};unsigned np=0;
 for(unsigned i=0;i<cnt;++i){
  U8 *r=b+d+i*16;U32 type=u32(r),len=u32(r+4);U64 off=u64(r+8)-0x50000000ull;
  if(off>n||len>n-off)return 0;
  Buf part={b+off,len};
  if(type==0x10)pages[np++]=part;
  else if(type==0x101)groups=part;
  else if(type==0xa8478889)values=part;
 }
 if(!groups.ptr||!values.ptr||!np||groups.n%272||values.n%16)return 0;
 a->row=calloc(1+groups.n/272*16,sizeof(Row));if(!a->row)return 0;
 for(size_t g=0;g<groups.n;g+=272)for(unsigned j=0;j<16;j++){
  U8 *r=groups.ptr+g;
  if(r[j]&0x80)continue;
  U8 *entry=r+16+j*16;U64 ix=u64(entry+8);
  if(u32(entry+4)||(ix&0xffffff)!=1)continue; // language-dependent selector, not a flat string
  if((ix>>24)>=values.n/16)return 0;
  U64 v=u64(values.ptr+(ix>>24)*16+8),pos=v>>20;
  U32 pg=v&0xfffff;if(pg<4)continue;pg-=4;
  if(pg>=np||pos>=pages[pg].n)return 0;
  char *s=(char*)pages[pg].ptr+pos;
  if(!memchr(s,0,pages[pg].n-pos))return 0;
  a->row[a->n++]=(Row){u32(entry),s,(size_t)(values.ptr-b)+(size_t)(ix>>24)*16+8};
 }
 qsort(a->row,a->n,sizeof(Row),keycmp);
 for(size_t i=1;i<a->n;i++)if(a->row[i-1].id==a->row[i].id)return 0;
 return 1;
}
static int table(Tab*a,const char*p){a->raw=readbuf(p);return decodeTable(a);}

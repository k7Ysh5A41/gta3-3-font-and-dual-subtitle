#pragma once
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>
typedef uint64_t U64;
#define COUNT(x) (sizeof(x)/sizeof((x)[0]))
#define CAP 6144
static U64 fnv(const void *p,size_t n){
 const unsigned char *q=p;U64 h=14695981039346656037ULL;
 while(n--)h=(h^*q++)*1099511628211ULL;
 return h;
}
static int starts(const char *s,const char *p){
 while(*p){if(!*s||tolower((unsigned char)*s++)!=tolower((unsigned char)*p++))return 0;}return 1;
}
typedef struct{char s[CAP];size_t n;int bad;} Str;
static void bytes(Str *a,const char *p,size_t n){
 if(n>=CAP-a->n){a->bad=1;return;}
 memcpy(a->s+a->n,p,n);a->n+=n;a->s[a->n]=0;
}
static void put(Str *a,const char *s){bytes(a,s,strlen(s));}
static int spacech(char x){return x==' '||x=='\r'||x=='\n'||x=='\t';}
static const char *skip(const char*s){while(spacech(*s))s++;return s;}
static void trimright(Str *a){while(a->n&&spacech(a->s[a->n-1]))a->s[--a->n]=0;}
static int visible(const char *s){
 while(*s){
  const char *e;
  if(*s=='~'&&(e=strchr(s+1,'~'))!=NULL){s=e+1;continue;}
  if(!spacech(*s))return 1;
  s++;
 }
 return 0;
}
static const char *sl(const char*s){
 while((s=strchr(s,'~'))!=NULL){if(starts(s,"~sl:")&&strchr(s+4,'~'))return s;s++;}
 return NULL;
}
static const char *after_sl(const char*s){return strchr(s+4,'~')+1;}
static int tone_only(const char*s){
 int in=0,any=0;const char *end;
 while(*s){
  if(starts(s,"~tone~")){in=!in;any=1;s+=6;continue;}
  if(*s=='~'&&(end=strchr(s+1,'~'))){s=end+1;continue;}
  if(!in&&!spacech(*s))return 0;
  s++;
 }
 return any&&!in;
}

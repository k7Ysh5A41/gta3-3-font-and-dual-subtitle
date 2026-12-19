#pragma once
#include "asset.h"
#include "rows.h"
typedef struct{const char*zh,*en;} Person;
static int namelike(const char*s){return s&&*s&&strlen(s)<=200&&!strpbrk(s,"\r\n\t{}<>%")&&!strstr(s,"~sl:");}
static void prefix(Str*out,const char*name,Key color,int eng){
 if(!namelike(name))return;
 const char*s=skip(name);size_t start=out->n;
 put(out,"~HC_0x");
 for(int sh=28;sh>=0;sh-=4)bytes(out,&"0123456789abcdef"[(color>>sh)&15],1);
 put(out,"~");size_t n=out->n;
 while(*s){
  const char*q;
  if(*s=='~'&&(q=strchr(s+1,'~'))){s=q+1;continue;}
  bytes(out,s,1);s++;
 }
 trimright(out);
 if(out->n>=n+3&&!memcmp(out->s+out->n-3,"：",3))out->n-=3;
 else if(out->n>n&&out->s[out->n-1]==':')out->n--;
 if(out->n==n){out->n=start;out->s[start]=0;return;}
 put(out,eng?":~s~ ":"：~s~");
}
// Hide paired CC spans before adding a name. An empty CC cue must not create a name-only row.
static void filter_cc(Str*out,const char*s,size_t n,int cc){
 const char*end=s+n;int hidden=0;
 while(s<end){
  if(end-s>=6&&starts(s,"~tone~")){
   if(cc)put(out,"~tone~");
   hidden=!hidden;s+=6;continue;
  }
  if(!cc&&!hidden&&*s=='['){
   const char*e=memchr(s,']',end-s);if(e&&e-s<180){s=e+1;continue;}
  }
  if(cc||!hidden)bytes(out,s,1);
  s++;
 }
 if(hidden)out->bad=1;
 trimright(out);
}
enum{NATIVE=0,REPLACE=1,HIDE=2};
static Person speaker(const Index*d,Key id,const char*sc){
 Person fallback={namelike(sc)?sc:NULL,NULL};
 if(!id||id==EMPTY_SPEAKER)return (Person){0};
 U32 l=0,r=d->h->names;
 while(l<r){U32 m=(l+r)/2;if(d->n[m].id<id)l=m+1;else r=m;}
 for(int pass=0;pass<2;pass++){
  Person hit={0};
  for(U32 j=l;j<d->h->names&&d->n[j].id==id;j++){
   const Name*x=d->n+j;
   if(!pass&&(!sc||strcmp(sc,d->pool+x->sc)))continue;
   const char*z=d->pool+x->zh,*e=d->pool+x->en;
   if(!namelike(z)||!namelike(e))continue;
   if(hit.zh&&(strcmp(z,hit.zh)||strcmp(e,hit.en)))return fallback;
   hit=(Person){z,e};
  }
  if(hit.zh)return hit;
 }
 return fallback;
}
static void groupLines(Str*out,const char*zh,const char*en,Person who,Key color,int names){
 Span z[32],e[32];int n=splitrows(zh,z,1),m=splitrows(en,e,1);
 if(!n&&visible(zh))z[n++]=(Span){zh,strlen(zh)};
 if(!m&&visible(en))e[m++]=(Span){en,strlen(en)};
 if(n>1&&m==1&&distribute(e[0],z,n,e))m=n;
 if(m>1&&n==1&&distribute(z[0],e,m,z))n=m;
 for(int lang=0;lang<2;lang++){
  int count=lang?m:n;Span*rows=lang?e:z,*peer=lang?z:e;
  for(int i=0;i<count;i++){
   if(i||(lang&&n))put(out,"~n~");
   if(!i&&names)prefix(out,lang?who.en:who.zh,color,lang);
   Span inherit={0};
   if((m==n||!i)&&i<(lang?n:m))inherit=initial(peer[i]);
   row_out(out,rows[i],inherit);
  }
 }
}
// No text matching. The native store has already selected and read the subtitle.
static int renderNative(const char*raw,Person who,Key color,int names,int cc,int mode,Str*out){
 if(!raw||!*raw||strlen(raw)>=CAP)return NATIVE;
 if(mode!=3&&!strstr(raw,SEP))return NATIVE;
 const char*p=raw;int pair=0,shown=0,hidden=0;
 while(*p){
  if(starts(p,"~sl:")&&strchr(p+4,'~')){
   const char*next=after_sl(p);bytes(out,p,next-p);p=next;
  }
  const char*end=sl(p);if(!end)end=p+strlen(p);
  if(p==end){if(!*p)break;continue;}
  Str card={0};bytes(&card,p,end-p);p=end;
  if(!visible(card.s)){put(out,card.s);continue;}
  char*sep=mode==3?NULL:strstr(card.s,SEP);size_t len=sizeof(SEP)-1;

  const char*en="";
  if(sep){*sep=0;en=sep+len;pair++;}
  Str a={0},b={0};
  filter_cc(&a,card.s,strlen(card.s),cc);filter_cc(&b,en,strlen(en),cc);
  if(a.bad||b.bad)return NATIVE;
  if(!visible(a.s)&&!visible(b.s)){hidden++;continue;}
  groupLines(out,skip(a.s),skip(b.s),who,color,names);shown++;
 }
 if(out->bad||out->n>=6040)return NATIVE;
 if(!shown&&hidden)return HIDE;
 if(!shown||(!pair&&mode!=3&&!hidden))return NATIVE;
 return REPLACE;
}

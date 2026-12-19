// Use the original cue boundaries and the OpenCC Taiwan variant and t2s dictionaries.
#include "common.h"
#include "rows.h"
typedef struct{const char *k,*v;} Lex;
#include "dict.h"
static void simplify(Str *out,const char*s,const Lex*d,size_t n){
 while(*s){
  if(*s=='~'){
   const char *e=strchr(s+1,'~');if(e){bytes(out,s,e+1-s);s=e+1;continue;}
  }
  if((unsigned char)*s<128){bytes(out,s++,1);continue;}
  size_t lo=0,hi=n;
  while(lo<hi){size_t m=(lo+hi)/2;if((unsigned char)d[m].k[0]<(unsigned char)s[0])lo=m+1;else hi=m;}
  const char *word=NULL;size_t best=0;
  size_t start=lo,end=n;int depth=0;
  while(start<end&&s[depth]){
   int c=(unsigned char)s[depth];
   lo=start;hi=end;while(lo<hi){size_t m=(lo+hi)/2;if((unsigned char)d[m].k[depth]<c)lo=m+1;else hi=m;}
   start=lo;hi=end;
   while(lo<hi){size_t m=(lo+hi)/2;if((unsigned char)d[m].k[depth]<=c)lo=m+1;else hi=m;}
   end=lo;if(start==end)break;
   depth++;
   if(!d[start].k[depth]){word=d[start++].v;best=depth;}
  }
  if(word){put(out,word);s+=best;}
  else{const char *q=s++;while((*s&0xc0)==0x80)s++;bytes(out,q,s-q);}
 }
}
static int to_sc(Str *out,const char*tw){
 Str mid={0};simplify(&mid,tw,dic0,COUNT(dic0));
 simplify(out,mid.s,dic1,COUNT(dic1));return !(out->bad||mid.bad);
}
typedef struct{const char *head,*body;size_t plen,len;int sound;} Card;
static int parse(const char*s,Card *a){
 int n=0;
 if(starts(skip(s),"~sl:"))s=skip(s);
 while(*s){
  if(n>=64)return 0;
  const char *p=s;
  if(starts(s,"~sl:")&&strchr(s+4,'~'))s=after_sl(s);
  const char *end=sl(s);if(!end)end=s+strlen(s);
  if(end==s){if(p==s)return 0;continue;}
  Str check={0};bytes(&check,s,end-s);if(check.bad)return 0;
  if(!visible(check.s)){s=end;continue;}
  a[n++]=(Card){p,s,(size_t)(s-p),(size_t)(end-s),0};s=end;
 }
 return n;
}
static int norm(Str *out,const Card *c,int en){
 const char *s=c->body,*end=s+c->len;int tone=0;
 s=skip(s);
 while(s<end){
  if(*s=='~'){
   const char*q=memchr(s+1,'~',end-s-1);if(!q)return 0;
   if(starts(s,"~tone~")){put(out,"~tone~");tone=!tone;}
   else if(starts(s,"~n~"))put(out,"~n~");
   else if(!en||tint(s)||starts(s,"~color_subtitle_")||starts(s,"~colour_subtitle_")||starts(s,"~s~")||starts(s,"~h~")||starts(s,"~italic~"))bytes(out,s,q-s+1);
   s=q+1;continue;
  }
  if(*s=='['&&!tone){
   const char*q=memchr(s+1,']',end-s-1);
   if(q&&q-s<=180){put(out,"~tone~");bytes(out,s,q-s+1);put(out,"~tone~");s=q+1;continue;}
  }
  if(*s=='\n'||*s=='\r'){put(out,"~n~");if(*s=='\r'&&s+1<end&&s[1]=='\n')s++;}else bytes(out,s,1);
  s++;
 }
 trimright(out);return !out->bad&&!tone;
}
static int weight(const char *s,size_t n){
 int count=0,tag=0;
 for(size_t i=0;i<n;i++){if(s[i]=='~'){tag=!tag;continue;}if(!tag&&((s[i]&0xc0)!=0x80)&&!spacech(s[i]))count++;}
 return count?count:1;
}
// Preserve every byte of the primary language, including leading format
// tags, empty time slots and punctuation. Only insert at cue ends.
static int appendEnglish(Str*out,const char*cn,const char*en,int*reflow){
 Card z[64],e[64],spoken[64],sound[64];int nz=parse(cn,z),ne=parse(en,e);
 if(!nz||!ne)return 0;
 int ns=0,nt=0,n=0,total=0;
 for(int i=0;i<nz;i++){
  Str s={0};if(!norm(&s,z+i,0))return 0;
  z[i].sound=tone_only(s.s);
  if(!z[i].sound){n++;total+=weight(z[i].body,z[i].len);}
 }
 for(int i=0;i<ne;i++){
  Str s={0};if(!norm(&s,e+i,1))return 0;
  if(tone_only(s.s))sound[nt++]=e[i];else spoken[ns++]=e[i];
 }
 if((!n)!=(!ns))return 0;
 Str joined={0};size_t cut[65]={0};
 if(ns!=n){
  *reflow=1;
  for(int i=0;i<ns;i++){
   Str s={0};if(!norm(&s,spoken+i,1))return 0;
   if(joined.n)put(&joined," ");
   put(&joined,s.s);
  }
  if(joined.bad||!visible(joined.s))return 0;
  cut[n]=joined.n;
  if(n>1){
   int gaps[CAP/2],gc=0,tone=0;
   for(size_t i=0;i<joined.n;i++){
    const char*t=joined.s+i;
    if(*t=='~'){
     const char*end=strchr(t+1,'~');if(!end)return 0;
     if(starts(t,"~tone~"))tone=!tone;
     i=(size_t)(end-joined.s);continue;
    }
    if(!tone&&i&&spacech(*t)&&!spacech(t[-1])&&gc<(int)COUNT(gaps))gaps[gc++]=(int)i;
   }
   if(gc>=n-1){
    int k=0,cnt=0,acc=0;
    for(int i=0;i<nz&&cnt<n-1;i++)if(!z[i].sound){
     acc+=weight(z[i].body,z[i].len);cnt++;int aim=(int)(joined.n*acc/total),best=k,cost=INT_MAX;
     for(int j=k;j<=gc-(n-cnt);j++){
      int score=abs(gaps[j]-aim)-(strchr(",.!?;:",joined.s[gaps[j]-1])?4:0);
      if(score<cost){cost=score;best=j;}
     }
     cut[cnt]=gaps[best];k=best+1;
    }
   }else{
    // A single English word cannot be split across several Chinese cues.
    // Keep the English exactly once. Never invent another line to fill a gap.
    if(strstr(joined.s,"~tone~"))return 0;
    *reflow=2;
   }
  }
 }
 const char*pos=cn;int sp=0,cc=0,made=0;
 for(int k=0;k<nz;k++){
  const char*end=z[k].body+z[k].len;bytes(out,pos,end-pos);pos=end;
  Str v={0};
  if(z[k].sound){
   if(cc==nt)continue;
   if(!norm(&v,sound+cc++,1))return 0;
  }else{
   if(ns==n){if(!norm(&v,spoken+sp,1))return 0;}
   else if(*reflow==2){if(sp)continue;put(&v,joined.s);}
   else bytes(&v,joined.s+cut[sp],cut[sp+1]-cut[sp]);
   sp++;
  }
  if(v.bad||!visible(v.s))return 0;
  // Native reset + line break + reset distinguishes an inserted translation
  // from an original speaker or word-wrap break. The queue consumes it.
  put(out,SEP);
  put(out,skip(v.s));made++;
 }
 put(out,pos);
 return made&&!out->bad&&out->n<5600;
}

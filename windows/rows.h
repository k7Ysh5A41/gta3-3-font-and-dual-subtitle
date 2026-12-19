// Paired rows, grouped by speaker within one timed cue. No synthetic speaker IDs.
#pragma once
#include "common.h"
static int tint(const char *s){
 return starts(s,"~m~")||starts(s,"~c~")||starts(s,"~t~")||starts(s,"~g~")||
  starts(s,"~grey~")||starts(s,"~gray~")||starts(s,"~HC_")||
  starts(s,"~HUD_COLOUR_")||starts(s,"~HUD_COLOR_")||
  starts(s,"~COLOR_")||starts(s,"~COLOUR_");
}
static int rowbreak(const char*s){return *s=='\r'||*s=='\n'||(*s=='~'&&starts(s,"~n~"));}
static const char *pastbreak(const char*s){return s+(*s=='~'?3:(*s=='\r'&&s[1]=='\n'?2:1));}
static int foreign(const char*s){return starts(s,"~COLOR_SUBTITLE_FOREIGN_DIALOGUE~")||starts(s,"~COLOUR_SUBTITLE_FOREIGN_DIALOGUE~");}
typedef struct{const char*s;size_t n;} Span;
static void part(Str *out,Span t){bytes(out,t.s,t.n);}
static Span trimmed(const char*s,const char*end){
 while(s<end&&spacech(*s))s++;
 while(end>s&&spacech(end[-1]))end--;
 return (Span){s,(size_t)(end-s)};
}
static Span initial(Span x){
 const char *s=x.s,*end=s+x.n,*e;
 while(s<end&&*s=='~'&&(e=memchr(s+1,'~',(size_t)(end-s-1)))){
  if(tint(s))return (Span){s,(size_t)(e+1-s)};
  if(starts(s,"~tone~"))break;
  s=skip(e+1);
 }
 return (Span){0};
}
static int stopcolor(const char*s){return starts(s,"~s~")||starts(s,"~w~")||starts(s,"~COLOR_WHITE~");}
static int splitrows(const char *s,Span *x,int secondary){
 const char*beg=s;int n=0,words=0,cc=0;
 while(*s){
  if(!cc&&rowbreak(s)){
   if(words){if(n==32)return 0;x[n++]=trimmed(beg,s);words=0;}
   s=pastbreak(s);beg=s;continue;
  }
  if(*s=='~'){
   const char *e=strchr(s+1,'~');
   if(e){
    if(starts(s,"~tone~"))cc=!cc;
    if(!cc&&words&&secondary&&tint(s)&&!stopcolor(s)){
     // A short inline switch into a foreign language is not a new speaker.
     int boundary=!foreign(s)||!strstr(e+1,"~s~")||spacech(s[-1])||
       (s-beg>=3&&(!memcmp(s-3,"。",3)||!memcmp(s-3,"！",3)||!memcmp(s-3,"？",3)));
     if(boundary){if(n==32)return 0;x[n++]=trimmed(beg,s);beg=s;words=0;}
    }
    s=e+1;continue;
   }
  }
  if(!spacech(*s))words=1;
  s++;
 }
 if(words){if(n==32)return 0;x[n++]=trimmed(beg,s);}
 return n;
}
static int spanweight(Span t){
 int n=0,tag=0,cc=0;
 for(size_t i=0;i<t.n;i++){
  const char*s=t.s+i;
  if(*s=='~'){if(!tag&&starts(s,"~tone~"))cc=!cc;tag=!tag;}
  else if(!tag&&!cc&&((unsigned char)*s&192)!=128&&!spacech(*s))n++;
 }
 return n?n:1;
}
// Keep cuts at word boundaries and outside CC/format spans. Prefer punctuation
// and explicit language changes when a translation lost the original hard break.
static int distribute(Span body,Span *model,int n,Span *dst){
 if(n<1||n>32)return 0;
 if(n==1){dst[0]=body;return 1;}
 int gaps[CAP/2],count=0,total=0,used=0,tag=0,cc=0,has=0;
 const char*s=body.s;
 for(int j=0;j<n;j++)total+=spanweight(model[j]);
 for(size_t i=0;i<body.n;i++){
  if(s[i]=='~'){if(!tag&&starts(s+i,"~tone~"))cc=!cc;tag=!tag;continue;}
  if(tag||cc)continue;
  if(!spacech(s[i])){
   if(has&&i&&spacech(s[i-1])&&count<(int)COUNT(gaps))gaps[count++]=(int)i;
   has=1;
  }
 }
 if(count<n-1)return 0;
 int first=0,prev=0;
 for(int i=1;i<n;i++){
  used+=spanweight(model[i-1]);int aim=(int)(body.n*used/total),pick=first,best=CAP*2;
  for(int j=first;j<=count-(n-i);j++){
   int off=gaps[j],p=off-1;while(p>0&&spacech(s[p]))p--;
   int cost=abs(off-aim)-(strchr(".?!",s[p])?9:strchr(",;:",s[p])?3:0);
   if(starts(s+off,"In Spanish:")||starts(s+off,"In Creole:")||starts(s+off,"In French:"))cost-=CAP;
   if(cost<best){best=cost;pick=j;}
  }
  int end=gaps[pick];dst[i-1]=trimmed(s+prev,s+end);prev=end;first=pick+1;
 }
 dst[n-1]=trimmed(s+prev,s+body.n);return 1;
}
static int active_tint(Span t){
 int on=0;const char*e;
 for(const char*p=t.s;p<t.s+t.n;p++)if(*p=='~'&&(e=memchr(p+1,'~',t.s+t.n-p-1))){
  if(stopcolor(p))on=0;else if(tint(p))on=1;p=e;
 }
 return on;
}
static void row_out(Str*out,Span line,Span inherit){
 Span col=initial(line);
 if(!col.n&&inherit.n)part(out,inherit);
 part(out,line);
 if((active_tint(line)||(!col.n&&inherit.n))&&
   !(line.n>=3&&starts(line.s+line.n-3,"~s~")))put(out,"~s~");
}

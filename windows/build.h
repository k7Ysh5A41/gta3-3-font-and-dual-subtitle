// Builds a local VI captions pack from the player's 3 locale archives.
// Tables and dialogue references adapted from the previous VI-Bilingual tool.
#include <limits.h>
#include "asset.h"
#include "common.h"
#include "compose.h"

#include "mixed.h"
#include "tables.h"
#include "speakers.h"
#include "defer.h"
static U32 label(const char*s){
 U32 h=0;for(;*s;++s){h+=tolower((unsigned char)*s);h+=h<<10;h^=h>>6;}
 h+=h<<3;h^=h>>11;return h+(h<<15);
}
#include "phone.h"
#include "Missions.h"
typedef struct {void *p;size_t n,cap;} Vec;
typedef struct{
 Phone sms;Vec keys,info,edits,names,pool;
 size_t tables,recognized,paired,converted,retained,partial,reflow,tooLarge,files,cc,untouched,tagged,missing;
 int mode,domain,keepSub,keepPhone,missionMode,keepMission;
 size_t missionFound,missionChanged,missionPaired;
 Index saved; Buf previous; unsigned seenOld;
 Buf (*readOld)(unsigned,const char*);
} Build;
static void *append(Vec *a,size_t n){
 if(n>0x3fffffff||a->n>0x3fffffff-n){puts("Pack too large");exit(2);}
 if(a->n+n>a->cap){
  size_t cap=2*(a->n+n)+4096;void*p=realloc(a->p,cap);
  if(!p){puts("Out of memory");exit(2);}a->p=p;a->cap=cap;
 }
 void *dst=(char*)a->p+a->n;a->n+=n;return dst;
}
static U32 save(Vec *a,const char *s,size_t len){
 U32 offset=(U32)a->n;char*p=append(a,len+1);memcpy(p,s,len);p[len]=0;return offset;
}
static U32 saves(Vec *a,const char *s){return save(a,s,strlen(s));}
static void convo(Build *a,Buf v){
 const U8*b=v.ptr;if(v.n<24||memcmp(b,"PSIN",4))return;
 size_t n=((size_t)b[4]<<24)+(b[5]<<16)+(b[6]<<8)+b[7];if(n>v.n)return;
 size_t k=8,nd=0;int first=0,second=0;size_t addr[4096];
 while(k+16<=n&&u64(b+k+8)==0xaaaaaaaaaaaaaaaaULL){
  if(nd==COUNT(addr))return;
  first|=u32(b+k)==0xedaf33b4;second|=u32(b+k)==0x06a04d25;nd++;k+=16;
 }
 if(!first||!second)return;
 for(size_t i=0;i<nd;i++){k=(k+15)&~(size_t)15;addr[i]=k;k+=u32(b+12+16*i);if(k>n)return;}
 for(size_t i=0;i<nd;i++)if(u32(b+8+i*16)==0x7622c7f9){
  size_t size=u32(b+12+i*16);
  for(size_t j=0;j+40<=size;j+=40){
   U64 w=u64(b+addr[i]+j+8);size_t id=(w&0xfffff)-1,off=(w>>20)&0xfffffffffULL;
   if(id>=nd||u32(b+8+id*16)!=0x10||off>=u32(b+12+id*16))continue;
   const char*s=(const char*)b+addr[id]+off;
   const char*end=memchr(s,0,u32(b+12+id*16)-off);
   if(!end||end<=s||end-s>160||strspn(s,"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ_0123456789")!=(size_t)(end-s))continue;
   *(U32*)append(&a->keys,4)=label(s);
  }
 }
}
static void conversations(Build *a,const char *folder,int level){
 if(level>6)return;
 DIR*d=opendir(folder);if(!d)return;struct dirent*e;
 while((e=readdir(d))){
  char p[1024];if(e->d_name[0]=='.'||snprintf(p,sizeof p,"%s/%s",folder,e->d_name)>=(int)sizeof p)continue;
  struct stat st;if(stat(p,&st))continue;
  if(S_ISDIR(st.st_mode))conversations(a,p,level+1);
  else if(S_ISREG(st.st_mode)&&st.st_size>40&&st.st_size<(64<<20)){Buf b=readbuf(p);convo(a,b);free(b.ptr);}
 }
 closedir(d);
}
static int cmp64(const void*x,const void*y){U64 a=u64(x),b=u64(y);return (a>b)-(a<b);}
static int has(const U32*p,size_t n,U32 x){return n&&bsearch(&x,p,n,4,keycmp)!=NULL;}
static int tag(const char*s){
 while((s=strchr(s,'~'))){
  const char *end=strchr(s+1,'~');if(!end)break;
  if(starts(s,"~sl:")||starts(s,"~tone~")||starts(s,"~rp~")||starts(s,"~lr:")||starts(s,"~lr~")||
     starts(s,"~COLOR_SUBTITLE_")||starts(s,"~COLOUR_SUBTITLE_"))return 1;
  s=end+1;
 }
 return 0;
}
static int uicode(const char*s){return strpbrk(s,"<>{}%\t")||strstr(s,"~INPUT_")||strstr(s,"~BLIP_")||strstr(s,"~HUD_")||strstr(s,"~a~")||strstr(s,"~1~");}
static void release(Build*a){
 dropPhone(&a->sms);free(a->previous.ptr);free(a->keys.p);free(a->info.p);free(a->edits.p);free(a->names.p);free(a->pool.p);
}
static void w64(void*p,U64 n){memcpy(p,&n,8);}
static void w32(void*p,U32 n){memcpy(p,&n,4);}
static void w16(void*p,uint16_t n){memcpy(p,&n,2);}
static void align16(Vec*v){size_t n=(16-v->n%16)%16;if(n)memset(append(v,n),0,n);}
static const char*lookupKey(const Tab*t,U32 k){
 const Row*r=t->n?bsearch(&k,t->row,t->n,sizeof(Row),keycmp):NULL;return r?r->s:"";
}
static int toDisk(const char*name,const void*b,size_t n){
 FILE*f=fopen(name,"wb");if(!f)return 0;
 int ok=fwrite(b,1,n,f)==n;return !fclose(f)&&ok;
}
static int sameClock(const char*before,const char*after){
 const char*a=sl(before),*b=sl(after);
 while(a&&b){
  size_t n=after_sl(a)-a;
  if(n!=(size_t)(after_sl(b)-b)||memcmp(a,b,n))return 0;
  a=sl(after_sl(a));b=sl(after_sl(b));
 }
 return !a&&!b;
}
static int missionsOnly(const Build*a){
 return a->missionMode&&a->keepSub&&a->keepPhone;
}
// Only the global UI table holds these names. Retain other domains exactly,
// including any previously installed story and minigame translations.
static int copyOtherTables(Build*a,const char*output){
 if(!a->saved.h)return 1;
 for(U32 j=0;j<a->saved.h->files;j++){
  FileDesc f=a->saved.f[j];
  if(!f.domain&&!memcmp(f.stem,MISSION_TABLE,16))continue;
  char name[24],dest[1024];snprintf(name,sizeof name,"%.16s.zldbmt",f.stem);
  if(snprintf(dest,sizeof dest,"%s/%u_%s",output,f.domain,name)>=(int)sizeof dest)return 0;
  Buf b=a->readOld(f.domain,name);
  int ok=validImage(&a->saved,&f,b.ptr,b.n)&&toDisk(dest,b.ptr,b.n);
  free(b.ptr);if(!ok)return 0;
  const Change*changes=a->saved.c+f.first;
  f.first=(U32)(a->edits.n/sizeof(Change));
  size_t size=f.count*sizeof(Change);
  memcpy(append(&a->edits,size),changes,size);
  *(FileDesc*)append(&a->info,sizeof f)=f;a->files++;a->seenOld++;
 }
 return 1;
}
static int makeOne(Build*a,const Tab*z,const Tab*t,const Tab*e,const char*name,const char*dest){
 const U8*src=z->raw.ptr;size_t length=z->raw.n;
 unsigned n=u32(src+0x4c)&65535u,orig=n;
 size_t dd=u64(src+0x38)-0x50000000ULL;
 if(n>60||n<4||length>LIMIT_FILE||dd>length||16*n>length-dd)return 0;
 U8 dir[1024]={0};memcpy(dir,src+dd,16*n);
 if(u32(dir)!=0xa8478889||u32(dir+16)!=0x99331089||u32(dir+32)!=0x101)return 0;
 for(unsigned i=3;i<n;i++)if(u32(dir+i*16)!=0x10){
  fprintf(stderr,"Leaving non-flat SC table %s unchanged\n",name);a->partial++;a->tables++;return 1;
 }
 U64 h=14695981039346656037ULL;
 const Tab*keys=e->n?e:z;
 for(size_t i=0;i<keys->n;i++)h=(h^keys->row[i].id)*1099511628211ULL;
 int known=bsearch(&h,tables,COUNT(tables),sizeof(U64),cmp64)!=NULL;
 if(bsearch(&h,delayed,COUNT(delayed),sizeof(U64),cmp64))known=-1;
 Vec file={0};memcpy(append(&file,length),src,length);
 FileDesc f={0};f.labels=(U32)z->n;f.first=(U32)(a->edits.n/sizeof(Change));f.domain=a->domain;memcpy(f.stem,name,16);
 size_t pageStart=0;int ok=0;
 Phone*phone=&a->sms;
 Buf prior={0};const FileDesc*pf=NULL;
 if(a->saved.h)for(U32 j=0;j<a->saved.h->files;j++){
  const FileDesc*item=a->saved.f+j;
  if(item->domain!=f.domain||memcmp(item->stem,name,16))continue;
  pf=item;prior=a->readOld(f.domain,name);
  if(pf->labels!=f.labels||!validImage(&a->saved,pf,prior.ptr,prior.n))goto done;
  a->seenOld++;break;
 }
 int titleTable=!a->domain&&!strcmp(name,MISSION_TABLE);
 size_t candidates=0,firstMsg=phone->changed;
 // Cellphone resources refer to mixed tables. Reject isolated numeric
 // coincidences in unrelated tables and never promote a dialogue-only table.
 if(phone->enabled&&a->domain<2&&known!=1){
  for(size_t i=0;i<z->n;i++){
   U32 id=z->row[i].id;
   if(phoneKey(phone,id)&&!has(speakers,COUNT(speakers),id))candidates++;
  }
 }
 if(candidates<4){phone->ambiguous+=candidates;candidates=0;}
 for(size_t i=0;i<z->n;i++){
  const Row*r=z->row+i;U32 k=r->id;f.sig+=mix(k);const char*sc=r->s;
  if(!*sc||strlen(sc)>5450)continue;
  const char*tw=lookupKey(t,k),*en=lookupKey(e,k);
  if(strlen(tw)>5450||strlen(en)>5450){a->tooLarge++;continue;}
  int speaker=has(speakers,COUNT(speakers),k);
  int linked=has(a->keys.p,a->keys.n/4,k)||has(mixed,COUNT(mixed),k);
  int title=titleTable&&has(missionKeys,COUNT(missionKeys),k);
  int dial=!title&&!speaker&&((known>=0&&(known||linked))||tag(sc)||tag(en)||tag(tw))&&!uicode(sc)&&!uicode(en)&&!uicode(tw);
  int sms=!title&&!dial&&candidates&&phoneMatch(phone,k,speaker);
  int keeping=title?a->keepMission:((a->keepSub&&!sms)||(a->keepPhone&&!dial));
  if(!dial){
   if(a->mode&&!a->keepSub&&*en&&strlen(sc)<=160&&strlen(en)<=160&&strlen(tw)<=160&&!strpbrk(sc,"~[]<>%{}\t\r\n")&&!strpbrk(en,"~[]<>%{}\t\r\n")&&
      (speaker||(!strstr(sc,"。")&&!strstr(sc,"？")&&!strstr(sc,"！")&&!strpbrk(en,"!?")))){
    Str zh={0};if(a->mode!=1&&*tw&&!to_sc(&zh,tw))continue;
    Name who={k,0,0,0};who.sc=saves(&a->pool,sc);who.zh=zh.n?saves(&a->pool,zh.s):who.sc;who.en=saves(&a->pool,en);
    *(Name*)append(&a->names,sizeof who)=who;
   }
   if(!title&&!sms&&!keeping){a->untouched++;continue;}
  }
  Str cn={0},out={0};const char*primary=sc;
  if(keeping){
   if(!pf)continue;
   const Change*c=bsearch(&k,a->saved.c+pf->first,pf->count,sizeof(Change),keycmp);
   if(!c)continue;
   if(strcmp(sc,(const char*)prior.ptr+c->src))goto done;
   put(&out,(const char*)prior.ptr+c->dst);
   if(dial)a->recognized++;
  }else if(title){
   // Start with the original localized row, never append to an old overlay.
   a->missionFound++;
   if(a->missionMode!=1&&*tw){
    if(!to_sc(&cn,tw))goto done;
    if(cn.n)primary=cn.s;
   }
   put(&out,primary);
   if(a->missionMode!=3&&*en&&strcmp(primary,en)){
    put(&out," / ");put(&out,en);a->missionPaired++;
   }
   if(out.bad||out.n>5600)goto done;
   if(strcmp(out.s,sc))a->missionChanged++;
  }else if(sms){
   if(!phoneCompose(phone,&out,sc,tw,en)){a->untouched++;continue;}
   phone->byDomain[a->domain]++;
  }else{
  if(!a->mode)continue;
  a->recognized++;
  if(a->mode!=1&&*tw){if(!to_sc(&cn,tw)){a->tooLarge++;continue;}if(cn.n)primary=cn.s;}
  int flow=0;
  if(a->mode==3){put(&out,primary);a->converted++;}
  else if(strstr(primary,SEP)||strstr(en,SEP)){a->retained++;put(&out,primary);}
  else if(*en&&appendEnglish(&out,primary,en,&flow)){a->paired++;if(flow)a->reflow++;}
  else {if(!*en)a->missing++;else a->retained++;out=(Str){0};put(&out,primary);}
  if(out.bad||out.n>5600){a->tooLarge++;continue;}
  if(!sameClock(primary,out.s))goto done;
  }
  if(!strcmp(out.s,sc))continue;
  if(!pageStart||file.n+out.n+1-pageStart>1048576){
   if(n>=63)goto done;
   align16(&file);pageStart=file.n;w32(dir+16*n,16);w64(dir+16*n+8,0x50000000ULL+pageStart);n++;
  }
  size_t off=file.n;
  if(off>LIMIT_FILE-1-out.n||r->link>length-8)goto done;
  if(u64((U8*)file.p+r->link)!=u64(src+r->link))goto done;
  w64((U8*)file.p+r->link,((U64)(off-pageStart)<<20)|n);
  saves(&file,out.s);
  w32(dir+16*(n-1)+4,(U32)(file.n-pageStart));
  *(Change*)append(&a->edits,sizeof(Change))=(Change){k,(U32)((const U8*)sc-src),(U32)off};f.count++;
 }
 if(phone->changed!=firstMsg){
  phone->files++;
  if(phone->log)fprintf(phone->log,"table=%d_%.16s.zldbmt changed=%zu\n",a->domain,name,phone->changed-firstMsg);
 }
 if(pf&&pf->sig!=f.sig)goto done;
 a->tables++;
 if(!f.count){ok=1;goto done;}
 if(n==orig)goto done;
 align16(&file);size_t newdir=file.n;memcpy(append(&file,n*16),dir,n*16);
 U8*b=file.p;w64(b+0x38,0x50000000ULL+newdir);w16(b+0x4c,(uint16_t)n);
 if(u32(src+0x4c)>>16){
  size_t need=0;for(unsigned j=0;j<n;j++)need+=((size_t)u32(dir+16*j+4)+15)&~(size_t)15;
  w16(b+0x4e,(uint16_t)((need+4095)/4096));
 }
 if(file.n>LIMIT_FILE||!toDisk(dest,b,file.n))goto done;
 f.length=(U32)file.n;f.check=fnv(b,file.n);
 // Re-open and traverse the rewritten native map; every ID must resolve.
 Tab verify={0};ok=table(&verify,dest)&&verify.n==z->n&&verify.raw.n==file.n&&!memcmp(verify.raw.ptr,b,file.n);
 const Change*changes=(const Change*)a->edits.p+f.first;
 U32 cursor=0;
 for(size_t j=0;ok&&j<z->n;j++){
  const Row*r=z->row+j;const char*want=r->s;
  if(cursor<f.count&&changes[cursor].id==r->id)want=(const char*)b+changes[cursor++].dst;
  if(verify.row[j].id!=r->id||strcmp(verify.row[j].s,want))ok=0;
 }
 droptab(&verify);if(!ok||cursor!=f.count){ok=0;goto done;}
 *(FileDesc*)append(&a->info,sizeof f)=f;a->files++;
done:
 free(prior.ptr);free(file.p);return ok;
}
static int collect(Build*a,const char*sc,const char*tw,const char*en,const char*output){
 if(missionsOnly(a)&&(a->domain||!copyOtherTables(a,output)))return 0;
 if(!a->pool.n)saves(&a->pool,"");
 if(a->keys.n)qsort(a->keys.p,a->keys.n/4,4,keycmp);
 DIR*d=opendir(sc);if(!d)return 0;
 size_t before=a->tables;struct dirent*q;int ok=1;
 while(ok&&(q=readdir(d))){
  const char*stem=q->d_name;
  if(missionsOnly(a)&&strcmp(stem,MISSION_TABLE))continue;
  if(strlen(stem)!=23||strcmp(stem+16,".zldbmt")||strspn(stem,"abcdefABCDEF0123456789")!=16)continue;
  char x[1024],y[1024],v[1024],dst[1024];Tab z={0},t={0},e={0};
  if(snprintf(x,sizeof x,"%s/%s",sc,stem)>=1024||snprintf(y,sizeof y,"%s/%s",tw,stem)>=1024||
     snprintf(v,sizeof v,"%s/%s",en,stem)>=1024||snprintf(dst,sizeof dst,"%s/%d_%s",output,a->domain,stem)>=1024){ok=0;break;}
  struct stat st;
  ok=table(&z,x)&&(stat(v,&st)||table(&e,v))&&(stat(y,&st)||table(&t,y))&&makeOne(a,&z,&t,&e,stem,dst);
  if(!ok)fprintf(stderr,"Failed reading or verifying %s\n",stem);
  droptab(&z);droptab(&t);droptab(&e);
 }
 closedir(d);printf("SC-nonflat=%zu tables=%zu files=%zu captions=%zu paired=%zu converted=%zu emptyEN=%zu unpaired=%zu reflow=%zu skipped=%zu\n",a->partial,a->tables-before,a->files,a->recognized,a->paired,a->converted,a->missing,a->retained,a->reflow,a->tooLarge);fflush(stdout);
 return ok&&a->tables>before;
}
static int writeIndex(Build*a,const char*path){
 if(a->missionMode){
  printf("Mission titles: mode=%d matched=%zu paired=%zu changed=%zu\n",a->missionMode,a->missionFound,a->missionPaired,a->missionChanged);
  if(!a->missionChanged||(a->missionMode!=3&&!a->missionPaired))return 0;
 }
 if(!a->files||(a->mode&&!a->recognized&&!a->keepSub)||!a->edits.n||(a->saved.h&&a->saved.h->files!=a->seenOld))return 0;
 qsort(a->info.p,a->files,sizeof(FileDesc),byfile);
 if(a->names.n)qsort(a->names.p,a->names.n/sizeof(Name),sizeof(Name),keycmp);
 Header h={MAGIC,a->mode,(U32)a->files,(U32)(a->edits.n/sizeof(Change)),(U32)(a->names.n/sizeof(Name)),(U32)a->pool.n,0x604,0};
 Vec v={0};memcpy(append(&v,sizeof h),&h,sizeof h);Vec x[]={a->info,a->edits,a->names,a->pool};
 for(int i=0;i<4;i++)if(x[i].n)memcpy(append(&v,x[i].n),x[i].p,x[i].n);
 ((Header*)v.p)->checksum=fnv((U8*)v.p+sizeof h,v.n-sizeof h);
 int ok=toDisk(path,v.p,v.n);Buf b=readbuf(path);Index test;
 ok=ok&&b.n==v.n&&unpack(&test,b.ptr,b.n);free(b.ptr);free(v.p);return ok;
}

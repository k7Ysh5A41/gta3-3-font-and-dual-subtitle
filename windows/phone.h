// Native 0.6.3. The phone's record ID and its displayed text label may differ.
// Read only the message body and two response fields in the PSIN message map.
#pragma once
typedef struct {U32 *id;size_t n,cap;} IdList;
typedef struct{
 IdList body,reply;
 size_t blobs,records,noBody,choices,matched,replyHits,paired,changed,skipped,
 same,empty,twFallback,tooLong,ambiguous,files,byDomain[3],dyn,single,duplicates;
 int enabled,failed,mode;
 FILE*log;
} Phone;
static int addId(IdList*a,U32 k){
 if(!k||k==0xffffffffu)return 1;
 if(a->n==a->cap){
  if(a->n>=4000000)return 0;
  size_t next=a->cap?a->cap*2:1024;
  U32*p=realloc(a->id,next*sizeof(U32));if(!p)return 0;
  a->id=p;a->cap=next;
 }
 a->id[a->n++]=k;return 1;
}
static void dedupIds(IdList*a){
 if(!a->n)return;
 qsort(a->id,a->n,sizeof(U32),keycmp);
 size_t w=1;
 for(size_t i=1;i<a->n;i++)if(a->id[i]!=a->id[w-1])a->id[w++]=a->id[i];
 a->n=w;
}
static int inIds(const IdList*a,U32 k){return a->n&&bsearch(&k,a->id,a->n,4,keycmp)!=NULL;}
static void dropPhone(Phone*p){free(p->body.id);free(p->reply.id);}
static int phoneSource(Phone*p,Buf raw,int contacts){
 if(contacts)return 1; // not a source of labels for this feature
 if(p->blobs||!raw.ptr||raw.n<64||raw.n>(64u<<20))return 0;
 const U8*b=raw.ptr;
 if(memcmp(b,"PSIN",4))return 0;
 size_t end=((size_t)b[4]<<24)|((size_t)b[5]<<16)|((size_t)b[6]<<8)|b[7];
 if(end<56||end>raw.n)return 0;
 enum{MAX_SECTIONS=128,STRIDE=56,GROUP=16+16*STRIDE};
 Buf blocks[MAX_SECTIONS]={0};size_t num=0,off=8;const U8*root=NULL;
 while(off+16<=end&&u64(b+off+8)==0xaaaaaaaaaaaaaaaaULL){
  if(num==MAX_SECTIONS)return 0;
  blocks[num++].n=u32(b+off+4);off+=16;
 }
 for(size_t j=0;j<num;j++){
  off=(off+15)&~(size_t)15;
  if(off>end||blocks[j].n>end-off)return 0;
  blocks[j].ptr=raw.ptr+off;
  if(u32(b+8+16*j)==0x4b3ed433u){
   if(root||blocks[j].n!=208)return 0;
   root=blocks[j].ptr;
  }
  off+=blocks[j].n;
 }
 if(!root||off>end||end-off>=16)return 0;
 // Check the adjacent thread array to reject a different root layout.
 U64 threadRef=u64(root+16);size_t threadPage=threadRef&0xfffff,threadOffset=threadRef>>20;
 U32 lengths=u32(root+24);size_t threadCount=lengths&65535u,capacity=lengths>>16;
 if(!threadPage||threadPage>num||u32(b+8+16*(threadPage-1))!=0x100||threadCount>capacity||
    threadOffset>blocks[threadPage-1].n||capacity*40!=blocks[threadPage-1].n-threadOffset)return 0;
 U32 groups=u32(root+32),count=u32(root+36);
 U64 ref=u64(root+40);size_t idx=ref&0xfffff,pos=ref>>20;
 if(!idx||idx>num||u32(b+8+(idx-1)*16)!=0x102||!groups||(groups&(groups-1))||
    groups>65536||!count||count>16*groups)return 0;
 Buf m=blocks[idx-1];
 if(pos>m.n||m.n-pos!=(size_t)groups*GROUP)return 0;
 IdList seen={0};int ok=0;
 for(U32 i=0;i<groups;i++){
  const U8*g=m.ptr+pos+(size_t)i*GROUP;
  for(size_t j=0;j<16;j++){
   if(g[j]&128)continue;
   const U8*r=g+16+STRIDE*j;
   U32 key=u32(r);
   if(!key||key==UINT32_MAX||g[j]!=(key&127)||u32(r+4)||u32(r+16)!=key||
      !addId(&seen,key))goto done;
   U32 text=u32(r+24),left=u32(r+32),right=u32(r+36);
   if(!addId(&p->body,text)||!addId(&p->reply,left)||!addId(&p->reply,right))goto done;
   p->noBody+=!text;p->choices+=!!left+!!right;p->records++;
  }
 }
 dedupIds(&seen);
 if(p->records!=count||seen.n!=count||!p->body.n)goto done;
 p->blobs++;ok=1;
done:
 free(seen.id);return ok;
}
static void readyPhone(Phone*p){
 dedupIds(&p->body);dedupIds(&p->reply);
 size_t overlap=0;
 for(size_t i=0;i<p->reply.n;i++)overlap+=inIds(&p->body,p->reply.id[i]);
 if(p->log)fprintf(p->log,"SMS mode=%d parse_ok=%d records=%zu without_body=%zu response_slots=%zu\nbody_labels=%zu response_labels=%zu overlap=%zu distinct=%zu\n",
   p->mode,!!p->blobs,p->records,p->noBody,p->choices,p->body.n,p->reply.n,overlap,p->body.n+p->reply.n-overlap);
}
static int phoneKey(const Phone*p,U32 k){return inIds(&p->body,k)||inIds(&p->reply,k);}
static int phoneMatch(Phone*p,U32 k,int speaker){
 if(!p->enabled||speaker||!phoneKey(p,k))return 0;
 p->matched++;p->replyHits+=inIds(&p->reply,k);return 1;
}
// Consecutive ~1~ tokens can consume different positional arguments.
// Never double a dynamic value. Keep one localized copy of the original slot.
static int parameterCount(const char*s){
 int n=0;
 while(*s){
  if(*s=='~'){
   const char*end=strchr(s+1,'~');if(!end)return -1;
   if(starts(s,"~1~"))n++;
   else if(!starts(s,"~n~")&&!starts(s,"~BLIP_EMOJI_")&&!starts(s,"~EMOJI_"))return -1;
   s=end+1;continue;
  }
  if(strchr("{}\t",*s)||(*s=='%'&&s[1]&&strchr("sudif",s[1]))||(*s=='<'&&isalpha((unsigned char)s[1])))return -1;
  s++;
 }
 return n;
}
static int phoneCompose(Phone*p,Str*out,const char*sc,const char*tw,const char*en){
 int mode=p->mode;
 if(mode<1||mode>3||!*sc){p->empty++;return 0;}
 int args=parameterCount(sc);
 if(args<0){p->skipped++;return 0;}
 Str converted={0};const char*cn=sc;
 if(mode!=1){
  if(*tw&&parameterCount(tw)==args&&to_sc(&converted,tw)&&converted.n)cn=converted.s;
  else p->twFallback++;
 }
 int pair=0;
 if(mode!=3){
  if(!*en)p->empty++;
  else if(!strcmp(cn,en))p->same++;
  else if(args||parameterCount(en)>0)p->dyn++;
  else if(parameterCount(en)<0)p->skipped++;
  else if(!visible(cn)||!visible(en))p->duplicates++;
  else pair=1;
 }
 if(!pair&&!strcmp(cn,sc))return 0;
 put(out,cn);
 if(pair){put(out,"~n~");put(out,en);}
 if(out->bad||out->n>5600){p->tooLong++;return 0;}
 if(!strcmp(out->s,sc))return 0;
 p->changed++;p->paired+=pair;p->single+=!pair;
 return 1;
}
static int phoneSummary(Phone*p){
 if(!p->enabled)return 1;
 printf("短信模式 %d　匹配 %zu　改写 %zu　双语 %zu　单语改写 %zu\n",p->mode,p->matched,p->changed,p->paired,p->single);
 if(p->log){
  fprintf(p->log,"matched=%zu response_hits=%zu changed=%zu bilingual=%zu single_language_changes=%zu\n",p->matched,p->replyHits,p->changed,p->paired,p->single);
  fprintf(p->log,"base_changes=%zu story_changes=%zu tables=%zu TW_fallback=%zu\n",p->byDomain[0],p->byDomain[1],p->files,p->twFallback);
  fprintf(p->log,"same=%zu empty=%zu controls=%zu dynamic=%zu symbol_only=%zu too_long=%zu below_threshold=%zu\n",p->same,p->empty,p->skipped,p->dyn,p->duplicates,p->tooLong,p->ambiguous);
  fflush(p->log);
 }
 return !p->failed&&p->blobs&&p->changed>=4&&(p->mode==3||p->paired>=4);
}

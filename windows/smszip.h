// Small, self-contained ZIP writer for two metadata entries plus a text report.
#pragma once
typedef struct {const char*name;Buf data;U32 crc,start;} PhoneFile;
static U32 smsCRC(Buf b){
 U32 crc=~0u;
 for(size_t i=0;i<b.n;i++){crc^=b.ptr[i];for(int bit=0;bit<8;bit++)crc=(crc>>1)^(0xedb88320u&-(crc&1u));}
 return ~crc;
}
static void smsPut16(FILE*f,unsigned v){fputc(v&255,f);fputc((v>>8)&255,f);}
static void smsPut32(FILE*f,U32 v){smsPut16(f,v);smsPut16(f,v>>16);}
static int makeSmsZip(FILE*f,PhoneFile*files,int count){
 long dir=0;
 for(int central=0;central<2;central++){
  if(central)dir=ftell(f);
  for(int i=0;i<count;i++){
   PhoneFile*e=files+i;
   size_t len=strlen(e->name);
   if(!e->data.ptr||e->data.n==0||e->data.n>(64u<<20)||len>100)return 0;
   if(!central){e->start=(U32)ftell(f);e->crc=smsCRC(e->data);}
   smsPut32(f,central?0x02014b50:0x04034b50);if(central)smsPut16(f,20);
   smsPut16(f,20);smsPut16(f,0);smsPut16(f,0);smsPut16(f,0);smsPut16(f,0x21);
   smsPut32(f,e->crc);smsPut32(f,(U32)e->data.n);smsPut32(f,(U32)e->data.n);
   smsPut16(f,(unsigned)len);smsPut16(f,0);
   if(central){smsPut16(f,0);smsPut16(f,0);smsPut16(f,0);smsPut32(f,0);smsPut32(f,e->start);}
   fwrite(e->name,1,len,f);
   if(!central&&fwrite(e->data.ptr,1,e->data.n,f)!=e->data.n)return 0;
  }
 }
 long end=ftell(f);
 if(dir<=0||end<=dir)return 0;
 smsPut32(f,0x06054b50);smsPut32(f,0);smsPut16(f,count);smsPut16(f,count);
 smsPut32(f,(U32)(end-dir));smsPut32(f,(U32)dir);smsPut16(f,0);
 return !fflush(f)&&!ferror(f);
}

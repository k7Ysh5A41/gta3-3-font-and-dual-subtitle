#pragma once
// The only input is the local story000.rpf. Numeric archive paths are
// listed with an empty name file. Do not follow unrelated script archives.
static int identifyPhone(char*s){
 size_t len=strcspn(s,"\r\n");s[len]=0;
 if(!len||len>1500||!starts(s,"story000.rpf")||strstr(s,".."))return -1;
 for(char*t=s;*t;t++){if(*t=='\\')*t='/';if(!isalnum((unsigned char)*t)&&!strchr("._-/#",*t))return -1;}
 if(s[12]!='/')return -1;
 const char*k=strrchr(s,'/');if(!k)return -1;
 const char*files[]={"52fdc36226b76ab0","aa80bc769d1e8141","cellphone_texts","cellphone_contacts"};
 for(int i=0;i<4;i++){
  size_t n=strlen(files[i]);const char*name=k+1;
  if(starts(name,files[i])&&(!name[n]||name[n]=='.'))return i&1;
 }
 return -1;
}

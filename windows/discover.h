// Local extraction for the dedicated mobile text and contact resources.
// Only read the two metadata resources from the main story archive.
#pragma once
static int phoneCmd(const wchar_t*verb,const wchar_t*args,const wchar_t*savePath){
 Path exe,names,logpath;
 join(exe,game,L"game_scarlett_master.exe");join(names,work,L"empty.txt");join(logpath,home,L"Build_by_k7Ysh5A_41.log");
 wchar_t cmd[W*6];int n=swprintf(cmd,COUNT(cmd),L"\"%ls\" --names \"%ls\" --exe \"%ls\" %ls %ls",tool,names,exe,verb,args);
 if(n<=0||n>=(int)COUNT(cmd)-1)return 0;
 SECURITY_ATTRIBUTES at={sizeof(at),NULL,TRUE};
 HANDLE out=CreateFileW(savePath,GENERIC_WRITE,0,&at,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);
 if(out==INVALID_HANDLE_VALUE)return 0;
 HANDLE err=CreateFileW(logpath,FILE_APPEND_DATA,FILE_SHARE_READ,&at,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);
 HANDLE in=CreateFileW(L"NUL",GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,&at,OPEN_EXISTING,0,NULL);
 STARTUPINFOW si={0};PROCESS_INFORMATION pi={0};si.cb=sizeof(si);si.dwFlags=STARTF_USESTDHANDLES;
 si.hStdOutput=out;si.hStdError=err;si.hStdInput=in;
 int ok=err!=INVALID_HANDLE_VALUE&&in!=INVALID_HANDLE_VALUE&&CreateProcessW(tool,cmd,NULL,NULL,TRUE,CREATE_NO_WINDOW,NULL,work,&si,&pi);
 CloseHandle(out);if(err!=INVALID_HANDLE_VALUE)CloseHandle(err);if(in!=INVALID_HANDLE_VALUE)CloseHandle(in);
 if(ok){
  DWORD code=1;WaitForSingleObject(pi.hProcess,INFINITE);ok=GetExitCodeProcess(pi.hProcess,&code)&&!code;
  CloseHandle(pi.hProcess);CloseHandle(pi.hThread);
 }
 return ok;
}
#include "smszip.h"
#include "pathcheck.h"
#define STORYFILE L"pack\\story000\\story000.rpf"
static int keepExport(PhoneFile*items,int num){
 Buf report=readbuf("SMS-Report.txt");
 if(report.n)items[num++]=(PhoneFile){.name="PhoneCheck_by_k7Ysh5A_41.txt",.data=report};
 FILE*out=fopen("VI-SMS-Export.stage","wb");if(!out){free(report.ptr);return 0;}
 int ok=makeSmsZip(out,items,num);
 if(fclose(out))ok=0;
 free(report.ptr);
 if(!ok)return 0;
 for(int i=0;i<1000;i++){
  Path dst,leaf;
  if(!i)wcscpy(leaf,L"VI-SMS-Export.zip");
  else swprintf(leaf,W,L"VI-SMS-Export-%03d.zip",i);
  join(dst,home,leaf);
  if(MoveFileW(L"VI-SMS-Export.stage",dst)){puts("导出文件");show(dst);return 1;}
  if(GetLastError()!=ERROR_ALREADY_EXISTS&&GetLastError()!=ERROR_FILE_EXISTS)break;
 }
 return 0;
}
static int findPhone(Phone*p,int saveCopy){
 p->enabled=1;Path report,archive;join(archive,game,STORYFILE);
 join(report,home,L"PhoneCheck_by_k7Ysh5A_41.txt");
 if(!regular(archive)){puts("找不到剧情主包");show(archive);return 0;}
 FILE*log=fopen("SMS-Report.txt","wb");
 if(!log)return 0;
 fprintf(log,"VI SMS 0.6.4\narchive=pack/story000/story000.rpf\n");
 fputs("File name reference: OpenVI-CE / GTA6-StringsDatabase\n",log);
 puts("读取剧情主包目录。不会解压整个归档。");show(archive);fflush(stdout);
 wchar_t args[W*2+8];swprintf(args,COUNT(args),L"-r \"%ls\"",archive);
 int listed=phoneCmd(L"ls",args,L"phone-paths.txt");
 FILE*in=fopen("phone-paths.txt","rb");
 unsigned total=0,seen[2]={0};char match[2][1600]={{0}};
 if(in){
  char line[8192];
  while(fgets(line,sizeof line,in)){
   total++;int kind=identifyPhone(line);if(kind<0)continue;
   if(!seen[kind])strcpy(match[kind],line);
   seen[kind]++;fprintf(log,"match=%s\n",line);
   printf("%s\n",line);
  }
  fclose(in);
 }
 fprintf(log,"list_ok=%d entries=%u texts=%u contacts=%u\n",listed,total,seen[0],seen[1]);
 PhoneFile out[3]={0};int num=0,got=0;
 const char*names[]={"cellphone_texts.zmt","cellphone_contacts.zmt"};
 const wchar_t*temp[]={L"cellphone_texts.zmt",L"cellphone_contacts.zmt"};
 for(int k=0;k<2;k++){
  if(seen[k]!=1||(!saveCopy&&k))continue;
  Path suffix;
  if(!MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,match[k]+12,-1,suffix,W))continue;
  int n=swprintf(args,COUNT(args),L"\"%ls%ls\"",archive,suffix);
  if(n<1||n>=(int)COUNT(args)-1||!phoneCmd(L"cat",args,temp[k])){
   fprintf(log,"read_error=%s\n",names[k]);continue;
  }
  WIN32_FILE_ATTRIBUTE_DATA desc;
  if(!GetFileAttributesExW(temp[k],GetFileExInfoStandard,&desc)||desc.nFileSizeHigh||
     desc.nFileSizeLow<8||desc.nFileSizeLow>(64u<<20)){
   fprintf(log,"unexpected_size=%s\n",names[k]);continue;
  }
  Buf raw=readbuf(names[k]);
  if(!raw.ptr||raw.n<8){free(raw.ptr);continue;}
  if(!k)got=1;
  out[num++]=(PhoneFile){.name=names[k],.data=raw};
  fprintf(log,"%s bytes=%zu magic=%02X%02X%02X%02X\n",names[k],raw.n,raw.ptr[0],raw.ptr[1],raw.ptr[2],raw.ptr[3]);
  if(!saveCopy){p->log=log;if(!phoneSource(p,raw,k)){p->failed=1;fputs("Invalid message record map. No edits.\n",log);}}
 }
 fclose(log);p->log=NULL;
 int ok=got&&listed;
 if(saveCopy||!ok||p->failed){
  if(num&&got){int saved=keepExport(out,num);if(!saved)ok=0;}
 }
 for(int i=0;i<num;i++)free(out[i].data.ptr);
 if(!CopyFileW(L"SMS-Report.txt",report,FALSE))puts("无法写入旁边的 PhoneCheck_by_k7Ysh5A_41.txt。");
 if(!saveCopy){
  p->log=_wfopen(report,L"ab");readyPhone(p);
  if(p->failed||!p->blobs)ok=0;
 }
 if(!ok)puts("未能完整读取短信资源。查看 PhoneCheck_by_k7Ysh5A_41.txt 和 Build_by_k7Ysh5A_41.log。未切换插件。");
 return ok;
}

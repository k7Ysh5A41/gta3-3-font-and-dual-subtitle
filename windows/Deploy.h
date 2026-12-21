#pragma once
static int generate(int story,int mode,int smsMode,int missionMode);
#define SIGN L"_by_k7Ysh5A_41"
#define TD L"VI-Texts" SIGN
#define TP L"VI-Bilingual" SIGN L".dll"
#define FD L"VI-FontMap" SIGN
#define FP L"VI-FontMap" SIGN L".dll"
static Path root;
static int hadPrior,isFont,subPick,msgPick,missionPick,protect;
static const wchar_t *problem;
static int fail(const wchar_t*why){problem=why;return 0;}
static Buf loadWide(const wchar_t*path,size_t lim){
 FILE*f=_wfopen(path,L"rb");if(!f)return (Buf){0};
 if(fseek(f,0,SEEK_END)){fclose(f);return (Buf){0};}
 long n=ftell(f);rewind(f);
 if(n<1||(size_t)n>lim){fclose(f);return (Buf){0};}
 U8*b=malloc(n);
 if(b&&fread(b,1,n,f)!=(size_t)n){free(b);b=NULL;}
 fclose(f);return (Buf){b,b?(size_t)n:0};
}
static int digest(Buf b,const U8*want){
 U8 h[32];BCRYPT_ALG_HANDLE a=NULL;
 if(!b.ptr||BCryptOpenAlgorithmProvider(&a,BCRYPT_SHA256_ALGORITHM,NULL,0)<0)return 0;
 int ok=BCryptHash(a,NULL,0,b.ptr,(ULONG)b.n,h,sizeof h)>=0&&!memcmp(h,want,32);
 BCryptCloseAlgorithmProvider(a,0);return ok;
}
static int extractAsset(int id,const wchar_t*file){
 HRSRC r=FindResourceW(NULL,MAKEINTRESOURCEW(id),RT_RCDATA);if(!r)return 0;
 HGLOBAL g=LoadResource(NULL,r);if(!g)return 0;
 Buf src={(U8*)LockResource(g),SizeofResource(NULL,r)};
 if(id<101||id>109||!digest(src,hashes[id-101])||!write_new(file,src.ptr,(DWORD)src.n))return 0;
 Buf copy=loadWide(file,src.n);
 int ok=copy.n==src.n&&copy.ptr&&!memcmp(src.ptr,copy.ptr,src.n);free(copy.ptr);return ok;
}
static Buf oldTable(unsigned domain,const char*stem){
 wchar_t leaf[64];Path path;
 leaf[0]=L'0'+domain;leaf[1]=L'_';for(int i=0;i<16;i++)leaf[2+i]=stem[i];wcscpy(leaf+18,L".zldbmt");
 join(path,priorDir,leaf);return loadWide(path,LIMIT_FILE);
}
static int carry(Build*a){
 if(!hadPrior||(!a->keepSub&&!a->keepPhone&&!a->keepMission))return 1;
 Path file;join(file,priorDir,L"tables.idx");
 a->previous=loadWide(file,128u<<20);
 if(!unpack(&a->saved,a->previous.ptr,a->previous.n))return fail(L"原有索引无法读取，已保留原安装。");
 a->readOld=oldTable;
 if(a->keepSub){
  const Header*h=a->saved.h;a->mode=(int)h->mode;
  if(h->names)memcpy(append(&a->names,h->names*sizeof(Name)),a->saved.n,h->names*sizeof(Name));
  memcpy(append(&a->pool,h->pool),a->saved.pool,h->pool);
 }
 return 1;
}
static int prepare(void){
 Path od,op;
 join(mods,runner,L"mods");
 join(od,mods,isFont?L"VI-FontMap":L"VI-Texts");join(op,mods,isFont?L"VI-FontMap.dll":L"VI-Bilingual.dll");
 join(addon,mods,isFont?FD:TD);join(plugin,mods,isFont?FP:TP);
 if(!folder(mods)&&!CreateDirectoryW(mods,NULL))return fail(L"无法写入 VODKA 的 mods 目录。");
 if(exists(mods)&&(GetFileAttributesW(mods)&FILE_ATTRIBUTE_REPARSE_POINT))return fail(L"请使用实际的 mods 文件夹。");
 if(!isFont&&contains(mods,L"lt_hook.dll"))return fail(L"检测到 lt_hook.dll，请先停用。");
 int legacy=exists(op)||exists(od),fresh=exists(plugin)||exists(addon);
 if(legacy&&fresh)return fail(L"新旧插件同时存在，请先检查 mods。");
 hadPrior=legacy||fresh;
 wcscpy(priorDir,legacy?od:addon);wcscpy(priorPlug,legacy?op:plugin);
 if(hadPrior){
  if(!regular(priorPlug)||!folder(priorDir)||((GetFileAttributesW(priorDir)|GetFileAttributesW(priorPlug))&FILE_ATTRIBUTE_REPARSE_POINT))
    return fail(L"原有插件或目录不完整，未覆盖。");
  Buf before=loadWide(priorPlug,2u<<20);
  int ok=digest(before,legacy?(isFont?oldFont:oldText):hashes[isFont?2:1]);
  if(!ok&&!isFont&&!legacy)ok=digest(before,textV10);
  if(!ok&&isFont)ok=digest(before,legacy?oldShadow:hashes[7]);
  if(!ok&&isFont&&!legacy){
   for(size_t j=0;j<sizeof(fontReleases)/sizeof(fontReleases[0])&&!ok;j++)
    ok=digest(before,fontReleases[j]);
  }
  free(before.ptr);
  if(!ok)return fail(L"已有其他版本的插件，已保留。请检查 mods。");
 }
 return 1;
}
#include "Switch.h"
static int fontPick,shadowPick;
static int stageSelected(Publication*p,int font){
 isFont=font;
 if(!prepare())return 0;
 join(stage,work,font?L"FontOverlay":L"Overlay");
 join(tmp,work,font?L"NewFont.tmp":L"NewText.tmp");
 if(!extractAsset(font?(shadowPick?108:103):102,tmp))return fail(L"插件校验失败，请检查磁盘空间。");
 if(font){
  if(!CreateDirectoryW(stage,NULL))return fail(L"无法创建字体包临时目录。");
  const wchar_t*names[]={L"gfxfontlib_chinese_simplified.gfx",L"language_sheets.zmt",L"styles_catalog.zmt"};
  for(int i=0;i<3;i++){
   Path file;progress(8+i);join(file,stage,names[i]);
   if(!extractAsset(i==2&&shadowPick?109:104+i,file))return fail(L"字体文件校验失败，原安装未更改。");
  }
 }else{
  int story=contains(game,STORYFILE);
  if(!story&&(msgPick||(hadPrior&&subPick)))return fail(L"缺少 pack\\story000\\story000.rpf，未更改插件。");
  if(!extractAsset(101,tool))return fail(L"资源读取工具解包失败。");
  if(!generate(story,subPick,msgPick,missionPick))return 0;
 }
 capture(p);return 1;
}
static int perform(void){
 protect=0;problem=NULL;
 Path leaf;
 swprintf(leaf,W,L"VI-Work-%lu-%llu",(unsigned long)GetCurrentProcessId(),(unsigned long long)GetTickCount64());
 join(work,runner,leaf);join(tool,work,L"vicerpf.exe");join(home,runner,L"VI-Logs" SIGN);
 if(!folder(home)&&!CreateDirectoryW(home,NULL))return fail(L"无法创建日志目录。");
 if(!CreateDirectoryW(work,NULL))return fail(L"无法在 VODKA 目录写入临时文件。");
 int ok=0,count=0;Publication items[2]={0};
 if(!SetCurrentDirectoryW(work)){clean(work);return fail(L"临时目录不可用。");}
 if(subPick||msgPick||missionPick){
  if(!stageSelected(&items[count],0))goto finish;
  count++;
 }
 if(fontPick){
  if(!stageSelected(&items[count],1))goto finish;
  count++;
 }
 progress(7);ok=activate(items,count);
finish:
 if(!SetCurrentDirectoryW(root))protect=1;
 if(!protect)clean(work);
 if(!ok&&!problem)problem=L"安装失败，请检查 VODKA 目录下的安装日志。";
 return ok;
}

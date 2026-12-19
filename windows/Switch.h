#pragma once
// A batch has up to two plugins. All selected payloads are staged before
// the first move. Reverse the entire journal if either publication fails.
typedef struct {
 Path source,dest,sourceDLL,destDLL,oldDir,oldDLL,backup,backupDir,backupDLL;
 int previous,font;
} Publication;
static void capture(Publication *p){
 p->previous=hadPrior;p->font=isFont;
 wcscpy(p->source,stage);wcscpy(p->sourceDLL,tmp);
 wcscpy(p->dest,addon);wcscpy(p->destDLL,plugin);
 wcscpy(p->oldDir,priorDir);wcscpy(p->oldDLL,priorPlug);
}
static int activate(Publication *items,int count){
 struct {const wchar_t *from,*to;} moves[8];
 int total=0,done=0;
 if(count<1||count>2)return fail(L"请选择要安装的项目。");
 for(int i=0;i<count;i++){
  Publication*p=&items[i];
  if(p->previous){
   Path backups,leaf;join(backups,runner,L"VI-Backup" SIGN);
   if(!folder(backups)&&!CreateDirectoryW(backups,NULL))goto backupFailure;
   SYSTEMTIME t;GetLocalTime(&t);
   swprintf(leaf,W,L"%ls-%04d%02d%02d-%02d%02d%02d-%llu",p->font?L"Font":L"Text",t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute,t.wSecond,(unsigned long long)GetTickCount64());
   join(p->backup,backups,leaf);
   if(!CreateDirectoryW(p->backup,NULL)){p->backup[0]=0;goto backupFailure;}
   join(p->backupDir,p->backup,wcsrchr(p->oldDir,L'\\')+1);
   join(p->backupDLL,p->backup,wcsrchr(p->oldDLL,L'\\')+1);
   moves[total].from=p->oldDLL;moves[total++].to=p->backupDLL;
   moves[total].from=p->oldDir;moves[total++].to=p->backupDir;
  }
  moves[total].from=p->source;moves[total++].to=p->dest;
  moves[total].from=p->sourceDLL;moves[total++].to=p->destDLL;
 }
 for(;done<total;done++){
  if(!MoveFileW(moves[done].from,moves[done].to)){
   while(done>0){
    --done;
    if(!MoveFileW(moves[done].to,moves[done].from))protect=1;
   }
   if(protect)return fail(L"还原未完成，请检查 VODKA 下的备份和工作目录。");
   for(int j=0;j<count;j++)if(items[j].backup[0])RemoveDirectoryW(items[j].backup);
   return fail(L"文件被占用或无法写入，已保留原安装。请退出游戏后重试。");
  }
 }
 return 1;
backupFailure:
 for(int j=0;j<count;j++)if(items[j].backup[0])RemoveDirectoryW(items[j].backup);
 return fail(L"无法创建备份目录，原安装未更改。");
}

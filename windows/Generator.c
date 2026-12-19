#include "build.h"
// generator SUB SC TW EN OUT [CONVERSATIONS|-] [cellphone_texts.zmt|-] [SMS] [MISSION]
int main(int argc,char**argv){
 if(argc<6||argc>10)return 2;
 Build b={0};b.mode=atoi(argv[1]);if(b.mode<0||b.mode>3)return 2;
 b.missionMode=argc>9?atoi(argv[9]):0;
 if(b.missionMode<0||b.missionMode>3)return 2;
 b.keepMission=!b.missionMode;b.keepSub=!b.mode;
 if(argc>6&&strcmp(argv[6],"-"))conversations(&b,argv[6],0);
 b.sms.mode=argc>8?atoi(argv[8]):argc>7?b.mode:0;
 b.keepPhone=!b.sms.mode;
 if(b.sms.mode<0||b.sms.mode>3){release(&b);return 2;}
 if(b.sms.mode){
  b.sms.enabled=1;b.sms.log=stdout;
  Buf raw=readbuf(argv[7]);int ok=phoneSource(&b.sms,raw,0);
  free(raw.ptr);if(!ok){release(&b);return 2;}
  readyPhone(&b.sms);
 }
 char p[1024];snprintf(p,sizeof p,"%s/tables.idx",argv[5]);
 int ok=collect(&b,argv[2],argv[3],argv[4],argv[5])&&phoneSummary(&b.sms)&&writeIndex(&b,p);
 release(&b);return !ok;
}

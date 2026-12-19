#pragma once
enum {Idle, ChooseGame, ChooseVodka, NeedArchive, ReadyToInstall, Locked};
typedef struct {int canInstall,reason;} UiState;
static UiState evaluate(int gameExe,int vodkaExe,int story,int sub,int sms,int mission,int font,int locked){
 int text=sub||sms||mission;
 int reason=locked?Locked:(!font&&!text)?Idle:(text&&!gameExe)?ChooseGame:!vodkaExe?ChooseVodka:(sms&&!story)?NeedArchive:ReadyToInstall;
 return (UiState){reason==ReadyToInstall,reason};
}

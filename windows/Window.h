#pragma once
#include "State.h"
#include <dwmapi.h>
#define PAPER RGB(16,16,35)
#define CARD RGB(28,28,52)
#define FIELD RGB(22,22,44)
#define PLUM RGB(40,25,56)
#define INK RGB(251,248,255)
#define MUTED RGB(186,185,211)
#define EDGE RGB(61,61,92)
#define PINK RGB(255,118,177)
#define PEACH RGB(255,183,134)
#define AQUA RGB(110,232,221)
#define LIGHT RGB(66,39,70)
#define OVER RGB(43,42,72)
#define INSTALLALL 300
#define FONTCHECK 301
#define SHADOWCHECK 302
#define AUTHOR 401
#define GROUPLINK 402
#define CW 760
#define CH 684
#define STYLE (WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX|WS_CLIPCHILDREN)
static HWND editbox[2],choose[2],choice[3][4],go,fonts,shadowCheck,links[2];
static HFONT typeface[7];
static HBITMAP coast,mark;
static HBRUSH fieldBrush;
static const wchar_t*const url[]={
 L"https://space.bilibili.com/175659130",
 L"https://qun.qq.com/universal-share/share?ac=1&authKey=9w6HtvFVn77p0AQzowwJr5gJkJxjFg6TVkbDrBnJjP73HJ8FpgH8ljxIsiXr2het&busi_data=eyJncm91cENvZGUiOiIyMTk3NDM1MDIiLCJ0b2tlbiI6IlZESGxGd242aDE5R3hvNTRVdm1yNllFZzdtSTR4QlhSNWZpdXg2WFI5bis4TnZwTFFmZ3o2SVZqbmhiY3pMMVgiLCJ1aW4iOiI4NzIwNTA4NjEifQ%3D%3D&data=w9vZkJsGbwSDnWpawOUBG2tjICmbkZAoFCglQXIsmYqDjn2K7UNNKon25nL6n_KllfJnxJQ_lkRBBZCgBMHb9A&svctype=4&tempid=h5_group_info"
};
static int scale=96,on,ready,stageNo,feedback,sub,phone,mission;
static wchar_t status[300];
static const wchar_t *modes[]={L"不安装",L"原版简体 + 英语",L"繁转简 + 英语",L"仅繁转简"};
static const wchar_t *exeNames[]={L"game_scarlett_master.exe",L"vodka.exe"};
static const wchar_t *steps[]={L"正在准备资源…",L"正在读取手机信息…",L"正在核对对白编号…",L"正在生成基础文本…",L"正在生成剧情文本…",L"正在核对小游戏文本…",L"正在校验生成结果…",L"正在切换插件…",L"正在安装字体包…",L"正在校验字体映射…",L"正在校验界面样式…"};
static int px(int n){return MulDiv(n,scale,96);}
static RECT box(int x,int y,int w,int h){return (RECT){px(x),px(y),px(x+w),px(y+h)};}
static void block(HDC dc,RECT r,COLORREF fill,COLORREF edge,int radius){
 HBRUSH br=CreateSolidBrush(fill);HPEN pen=CreatePen(PS_SOLID,1,edge);
 HGDIOBJ a=SelectObject(dc,br),b=SelectObject(dc,pen);
 RoundRect(dc,r.left,r.top,r.right,r.bottom,px(radius*2),px(radius*2));
 SelectObject(dc,b);SelectObject(dc,a);DeleteObject(pen);DeleteObject(br);
}
static void paintText(HDC dc,const wchar_t*txt,RECT r,int font,COLORREF c,int style){
 HGDIOBJ save=SelectObject(dc,typeface[font]);SetTextColor(dc,c);SetBkMode(dc,TRANSPARENT);
 DrawTextW(dc,txt,-1,&r,style|DT_SINGLELINE|DT_NOPREFIX|DT_VCENTER|DT_END_ELLIPSIS);SelectObject(dc,save);
}
static void line(HDC dc,int x,int y,int w,COLORREF color){
 RECT r=box(x,y,w,1);HBRUSH b=CreateSolidBrush(color);FillRect(dc,&r,b);DeleteObject(b);
}
static void refresh(void){InvalidateRect(window,NULL,FALSE);}
static void art(HDC dc,HBITMAP image,RECT r,int rad){
 BITMAP b;
 if(!image||!GetObjectW(image,sizeof b,&b))return;
 int saved=SaveDC(dc);
 HDC from=CreateCompatibleDC(dc);HGDIOBJ prev=SelectObject(from,image);
 if(rad){
  HRGN clip=CreateRoundRectRgn(r.left,r.top,r.right+1,r.bottom+1,px(2*rad),px(2*rad));
  ExtSelectClipRgn(dc,clip,RGN_AND);DeleteObject(clip);
 }
 SetStretchBltMode(dc,HALFTONE);SetBrushOrgEx(dc,0,0,NULL);
 StretchBlt(dc,r.left,r.top,r.right-r.left,r.bottom-r.top,from,0,0,b.bmWidth,b.bmHeight,SRCCOPY);
 SelectObject(from,prev);DeleteDC(from);RestoreDC(dc,saved);
}
static void sunset(HDC dc,RECT r,COLORREF c1,COLORREF c2,int radius){
 TRIVERTEX ends[2]={{r.left,r.top,GetRValue(c1)*256,GetGValue(c1)*256,GetBValue(c1)*256,0},
                    {r.right,r.bottom,GetRValue(c2)*256,GetGValue(c2)*256,GetBValue(c2)*256,0}};
 GRADIENT_RECT pair={0,1};
 int saved=SaveDC(dc);
 HRGN clip=CreateRoundRectRgn(r.left,r.top,r.right+1,r.bottom+1,px(radius*2),px(radius*2));
 ExtSelectClipRgn(dc,clip,RGN_AND);DeleteObject(clip);
 if(!GdiGradientFill(dc,ends,2,&pair,1,GRADIENT_FILL_RECT_H))block(dc,r,c2,c2,radius);
 RestoreDC(dc,saved);
}
static void stroke(HDC dc,COLORREF color,int width,int x,int y,int u,int v,int a,int b){
 HPEN pen=CreatePen(PS_SOLID,px(width),color);HGDIOBJ old=SelectObject(dc,pen);
 POINT points[]={{px(x),px(y)},{px(u),px(v)},{px(a),px(b)}};
 Polyline(dc,points,3);SelectObject(dc,old);DeleteObject(pen);
}
static void draw(HDC d){
 RECT c;GetClientRect(window,&c);
 HDC dc=CreateCompatibleDC(d);HBITMAP bm=CreateCompatibleBitmap(d,c.right,c.bottom);HGDIOBJ prev=SelectObject(dc,bm);
 HBRUSH bg=CreateSolidBrush(PAPER);FillRect(dc,&c,bg);DeleteObject(bg);
 art(dc,mark,box(24,15,48,48),10);
 paintText(dc,L"GTA6字体包安装器",box(86,14,222,50),2,INK,0);
 RECT versionBox=box(311,27,49,25);
 block(dc,versionBox,LIGHT,RGB(131,64,107),7);
 paintText(dc,L"1.0",versionBox,1,PINK,DT_CENTER);
 for(int k=0;k<2;k++){
  int y=80+52*k;
  paintText(dc,k?L"VODKA":L"游戏程序",box(26,y,160,22),1,INK,0);
  paintText(dc,exeNames[k],box(26,y+21,168,18),4,MUTED,0);
  block(dc,box(200,y,440,40),FIELD,GetFocus()==editbox[k]?AQUA:EDGE,8);
 }
 static const wchar_t*section[]={L"双语字幕",L"手机信息双语",L"任务名称双语"};
 for(int k=0;k<3;k++){
  int x=24+242*k,w=k?90:60;
  COLORREF accent=k==2?PEACH:k?AQUA:PINK;
  block(dc,box(x,400,228,210),CARD,EDGE,12);
  paintText(dc,section[k],box(x+16,407,196,36),1,INK,0);
  line(dc,x+16,445,196,EDGE);line(dc,x+16,444,w,accent);line(dc,x+16,445,w,accent);
 }
 COLORREF stateColor=feedback<0?RGB(255,155,140):feedback>0?AQUA:MUTED;
 block(dc,box(26,643,7,7),on?PINK:stateColor,on?PINK:stateColor,4);
 paintText(dc,status,box(44,625,468,44),3,stateColor,0);
 if(on){
  int pct=stageNo==7?98:stageNo>=8?(subPick||msgPick||missionPick?72+(stageNo-8)*9:24+(stageNo-8)*30):stageNo*(fontPick?10:14);
  line(dc,26,669,24+450*pct/100,PINK);
 }
 BitBlt(d,0,0,c.right,c.bottom,dc,0,0,SRCCOPY);SelectObject(dc,prev);DeleteObject(bm);DeleteDC(dc);
}
static void renderButton(HWND h,HDC dc,int hover){
 int id=GetDlgCtrlID(h),radio=id>=200&&id<230,checked=(radio||id==FONTCHECK||id==SHADOWCHECK)&&SendMessageW(h,BM_GETCHECK,0,0)==BST_CHECKED;
 int enabled=IsWindowEnabled(h),focused=GetFocus()==h;
 RECT r;GetClientRect(h,&r);
 wchar_t txt[100];GetWindowTextW(h,txt,100);
 COLORREF surface=radio?CARD:PAPER;
 if(id!=SHADOWCHECK){HBRUSH bg=CreateSolidBrush(surface);FillRect(dc,&r,bg);DeleteObject(bg);}
 if(id==AUTHOR||id==GROUPLINK){
  COLORREF color=!enabled?MUTED:hover||focused?INK:id==AUTHOR?PINK:AQUA;
  RECT t=r;t.right-=px(18);paintText(dc,txt,t,3,color,DT_RIGHT);
  int x=r.right-px(12),y=(r.bottom-px(8))/2;
  HPEN pen=CreatePen(PS_SOLID,px(1),color);HGDIOBJ save=SelectObject(dc,pen);
  MoveToEx(dc,x,y+px(8),NULL);LineTo(dc,x+px(8),y);LineTo(dc,x,y);
  MoveToEx(dc,x+px(8),y,NULL);LineTo(dc,x+px(8),y+px(8));
  SelectObject(dc,save);DeleteObject(pen);
  if(focused||hover)line(dc,6,22,id==AUTHOR?122:108,color);
 }else if(id==FONTCHECK){
  int hot=hover&&enabled;
  COLORREF accent=checked?AQUA:PINK,trim=focused?INK:checked?AQUA:hot?PINK:PAPER;
  RECT banner=r;
  if(checked||focused||hot){
   block(dc,r,trim,trim,14);
   InflateRect(&banner,-px(2),-px(2));
  }
  art(dc,coast,banner,13);
  paintText(dc,L"字体包",box(28,19,220,46),5,INK,0);
  paintText(dc,L"投影字幕  ·  JS5支持  ·  英语风格",box(29,70,277,24),0,RGB(240,218,240),0);
  COLORREF base=checked?RGB(24,62,73):hot?RGB(72,39,74):RGB(51,30,62);
  block(dc,box(28,116,150,46),base,checked||hot?accent:RGB(141,83,127),12);
  RECT check=box(40,126,26,26);
  if(checked){
   sunset(dc,check,RGB(146,251,216),RGB(76,222,231),7);
   stroke(dc,PAPER,3,46,139,51,144,60,134);
  }else{
   block(dc,check,accent,accent,7);
   InflateRect(&check,-px(2),-px(2));
   block(dc,check,PLUM,PLUM,5);
  }
  paintText(dc,txt,box(77,116,98,46),1,enabled?(checked?AQUA:INK):MUTED,0);
 }else if(id==SHADOWCHECK){
  COLORREF accent=!enabled?RGB(157,129,164):checked?RGB(255,174,127):PINK;
  COLORREF base=!enabled?RGB(57,38,65):hover?RGB(97,53,74):checked?RGB(79,41,61):RGB(51,30,62);
  block(dc,r,base,focused?INK:accent,12);
  if(focused){RECT inner=r;InflateRect(&inner,-px(2),-px(2));block(dc,inner,base,INK,10);}
  RECT check=box(12,10,26,26);
  if(checked){
   if(enabled)sunset(dc,check,RGB(255,192,127),PINK,7);
   else block(dc,check,accent,accent,7);
   stroke(dc,PAPER,3,18,23,23,28,32,18);
  }else{
   block(dc,check,accent,accent,7);
   InflateRect(&check,-px(2),-px(2));block(dc,check,PLUM,PLUM,5);
  }
  paintText(dc,txt,box(49,0,79,46),1,enabled?(checked?RGB(255,207,176):INK):accent,0);
 }else if(radio){
  int title=id>=220,sms=id>=210&&id<220;
  COLORREF accent=title?PEACH:sms?AQUA:PINK;
  COLORREF fill=checked?(title?RGB(73,46,49):sms?RGB(26,60,70):LIGHT):hover&&enabled?OVER:CARD;
  block(dc,r,fill,focused?accent:fill,6);
  int y=(r.bottom-px(16))/2;RECT dot={px(10),y,px(26),y+px(16)};
  block(dc,dot,fill,checked?accent:RGB(141,143,178),8);
  if(checked){InflateRect(&dot,-px(4),-px(4));block(dc,dot,accent,accent,4);}
  r.left+=px(38);paintText(dc,txt,r,checked?1:0,enabled?(checked?accent:INK):MUTED,0);
 }else if(id==INSTALLALL){
  COLORREF fg=enabled?PAPER:RGB(237,184,211);
  block(dc,r,enabled?RGB(91,43,83):RGB(56,34,62),focused?INK:enabled?RGB(142,58,104):RGB(120,64,103),14);
  RECT face=r;InflateRect(&face,-px(3),-px(3));
  if(enabled)sunset(dc,face,hover?RGB(255,202,151):RGB(255,173,118),hover?RGB(255,145,199):RGB(255,93,170),11);
  else sunset(dc,face,RGB(99,58,79),RGB(77,43,80),11);
  paintText(dc,on?L"安装中":txt,box(8,0,163,56),6,fg,DT_CENTER);
  if(!on){
   stroke(dc,fg,3,123,28,131,28,141,28);
   stroke(dc,fg,3,134,21,141,28,134,35);
  }
 }else{
  block(dc,r,hover&&enabled?EDGE:OVER,focused?INK:EDGE,8);
  paintText(dc,txt,r,1,enabled?INK:MUTED,DT_CENTER);
 }
}
static LRESULT CALLBACK buttonProc(HWND h,UINT m,WPARAM wp,LPARAM lp,UINT_PTR slot,DWORD_PTR hot){
 if(m==WM_ERASEBKGND)return 1;
 if(m==WM_PAINT||m==WM_PRINTCLIENT){
  PAINTSTRUCT ps;HDC dc=m==WM_PAINT?BeginPaint(h,&ps):(HDC)wp;
  if(GetDlgCtrlID(h)==FONTCHECK){
   RECT r;GetClientRect(h,&r);
   HDC buf=CreateCompatibleDC(dc);HBITMAP bm=CreateCompatibleBitmap(dc,r.right,r.bottom);
   HGDIOBJ old=SelectObject(buf,bm);renderButton(h,buf,(int)hot);
   BitBlt(dc,0,0,r.right,r.bottom,buf,0,0,SRCCOPY);
   SelectObject(buf,old);DeleteObject(bm);DeleteDC(buf);
  }else renderButton(h,dc,(int)hot);
  if(m==WM_PAINT)EndPaint(h,&ps);return 0;
 }
 if((m==WM_MOUSEMOVE&&!hot)||m==WM_MOUSELEAVE){
  if(!hot){TRACKMOUSEEVENT t={sizeof t,TME_LEAVE,h,0};TrackMouseEvent(&t);}
  SetWindowSubclass(h,buttonProc,slot,m==WM_MOUSEMOVE);InvalidateRect(h,NULL,FALSE);
 }
 if(m==WM_SETCURSOR&&IsWindowEnabled(h)){SetCursor(LoadCursor(NULL,IDC_HAND));return TRUE;}
 LRESULT out=DefSubclassProc(h,m,wp,lp);
 if(m==BM_SETCHECK||m==WM_ENABLE||m==WM_SETFOCUS||m==WM_KILLFOCUS||m==BM_SETSTATE||m==WM_SETTEXT||m==WM_LBUTTONUP||m==WM_LBUTTONDOWN)InvalidateRect(h,NULL,FALSE);
 return out;
}
static void position(HWND h,int x,int y,int w,int ht){
 RECT r=box(x,y,w,ht);MoveWindow(h,r.left,r.top,r.right-r.left,r.bottom-r.top,TRUE);
 SendMessageW(h,WM_SETFONT,(WPARAM)typeface[0],TRUE);
}
static void arrange(UINT dpi,RECT area,int x,int y,int center){
 int maxW=area.right-area.left,maxH=area.bottom-area.top;
 UINT n=dpi;
 RECT r;
 for(;;){
  scale=n;r=box(0,0,CW,CH);AdjustWindowRectExForDpi(&r,STYLE,FALSE,0,dpi);
  if((r.right-r.left<=maxW-8&&r.bottom-r.top<=maxH-8)||n<=72)break;
  n-=2;
 }
 int w=r.right-r.left,h=r.bottom-r.top;
 if(center){x=area.left+(maxW-w)/2;y=area.top+(maxH-h)/2;}
 if(x+w>area.right)x=area.right-w;if(y+h>area.bottom)y=area.bottom-h;
 if(x<area.left)x=area.left;if(y<area.top)y=area.top;
 SetWindowPos(window,NULL,x,y,w,h,SWP_NOACTIVATE|SWP_NOZORDER);
 HFONT old[7];memcpy(old,typeface,sizeof old);
 int sizes[]={15,15,24,14,12,34,20};
 for(int i=0;i<7;i++)typeface[i]=CreateFontW(-px(sizes[i]),0,0,0,i==1||i==2||i>=5?FW_BOLD:FW_NORMAL,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,i==4?L"Segoe UI":L"Microsoft YaHei UI");
 position(links[0],588,14,148,25);position(links[1],602,40,134,25);
 for(int k=0;k<2;k++){
  position(editbox[k],211,90+52*k,418,22);position(choose[k],652,80+52*k,84,40);
 }
 for(int k=0;k<3;k++)for(int j=0;j<4;j++)position(choice[k][j],34+242*k,454+37*j,208,34);
 position(fonts,24,196,712,188);position(go,530,619,206,56);
 position(shadowCheck,214,312,132,46);
 // Keep the separate check target over the banner at all DPI settings.
 RECT sc;GetClientRect(shadowCheck,&sc);
 HRGN shape=CreateRoundRectRgn(0,0,sc.right+1,sc.bottom+1,px(24),px(24));
 if(shape&&!SetWindowRgn(shadowCheck,shape,TRUE))DeleteObject(shape);
 SetWindowPos(shadowCheck,choose[1],0,0,0,0,SWP_NOSIZE|SWP_NOMOVE|SWP_NOACTIVATE);
 for(int i=0;i<7;i++)if(old[i])DeleteObject(old[i]);
 refresh();
}
static HWND control(int id,const wchar_t*name,DWORD flags,int edit){
 HWND h=CreateWindowExW(0,edit?L"EDIT":L"BUTTON",name,WS_CHILD|WS_VISIBLE|flags,0,0,1,1,window,(HMENU)(INT_PTR)id,GetModuleHandleW(NULL),NULL);
 if(!h)exit(2);
 if(edit)SendMessageW(h,EM_SETLIMITTEXT,W-1,0);else SetWindowSubclass(h,buttonProc,1,0);
 return h;
}
static int getFolder(int i,Path dest){
 Path raw,full;GetWindowTextW(editbox[i],raw,W);
 wchar_t*p=raw+wcsspn(raw,L" \t\"");size_t n=wcslen(p);
 while(n&&wcschr(L" \t\"",p[n-1]))p[--n]=0;
 if(!n||n>=W-160||wcschr(p,L'"'))return 0;
 DWORD len=GetFullPathNameW(p,W,full,NULL);if(!len||len>=W-160)return 0;
 wchar_t*last=wcsrchr(full,L'\\');if(!last||_wcsicmp(last+1,exeNames[i])||!regular(full))return 0;
 parent(full);wcscpy(dest,full);return 1;
}
static void update(void){
 if(!ready||on)return;
 int g=getFolder(0,game)&&gameok(game),v=getFolder(1,runner),story=g&&contains(game,STORYFILE);
 int font=SendMessageW(fonts,BM_GETCHECK,0,0)==BST_CHECKED;
 UiState state=evaluate(g,v,story,sub,phone,mission,font,0);
 EnableWindow(go,state.canInstall);EnableWindow(shadowCheck,font);
 static const wchar_t*info[]={L"请选择要安装的项目，未选中的项目会保留原设置。",L"请选择游戏主程序，所在目录需包含 data.rpf。",L"请选择有效的 vodka.exe。",L"手机信息需要 pack\\story000\\story000.rpf。",L"可以安装。请先关闭游戏与 VODKA。"};
 feedback=0;wcscpy(status,info[state.reason]);refresh();
}
static void browse(int i){
 Path file=L"";
 OPENFILENAMEW dlg={0};dlg.lStructSize=sizeof dlg;dlg.hwndOwner=window;dlg.lpstrFile=file;dlg.nMaxFile=W;
 dlg.lpstrTitle=i?L"选择 vodka.exe":L"选择 game_scarlett_master.exe";
 dlg.lpstrFilter=i?L"vodka.exe\0vodka.exe\0所有程序\0*.exe\0":L"game_scarlett_master.exe\0game_scarlett_master.exe\0所有程序\0*.exe\0";
 dlg.Flags=OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR|OFN_EXPLORER;
 if(GetOpenFileNameW(&dlg))SetWindowTextW(editbox[i],file);
}
static unsigned __stdcall task(void*unused){
 (void)unused;int ok=perform();PostMessageW(window,WM_APP+2,ok,0);return 0;
}
static void locked(int isBusy){
 on=isBusy;
 for(HWND h=GetWindow(window,GW_CHILD);h;h=GetWindow(h,GW_HWNDNEXT))EnableWindow(h,!on);
 if(!on)update();
}
static void startWork(void){
 if(on)return;
 update();if(!IsWindowEnabled(go))return;
 fontPick=SendMessageW(fonts,BM_GETCHECK,0,0)==BST_CHECKED;
 shadowPick=fontPick&&SendMessageW(shadowCheck,BM_GETCHECK,0,0)==BST_CHECKED;
 subPick=sub;msgPick=phone;missionPick=mission;stageNo=0;feedback=0;problem=NULL;
 locked(1);wcscpy(status,steps[0]);refresh();
 uintptr_t handle=_beginthreadex(NULL,8*1024*1024,task,NULL,0,NULL);
 if(handle)CloseHandle((HANDLE)handle);
 else{locked(0);feedback=-1;wcscpy(status,L"无法启动安装任务。");refresh();}
}
static LRESULT CALLBACK mainProc(HWND h,UINT m,WPARAM wp,LPARAM lp){
 switch(m){
 case WM_ERASEBKGND:return 1;
 case WM_PAINT:{PAINTSTRUCT ps;HDC dc=BeginPaint(h,&ps);if(ready)draw(dc);EndPaint(h,&ps);return 0;}
 case WM_CTLCOLORSTATIC:
 case WM_CTLCOLOREDIT:SetBkColor((HDC)wp,FIELD);SetTextColor((HDC)wp,INK);return (LRESULT)fieldBrush;
 case WM_DPICHANGED:{
  if(ready){RECT*r=(RECT*)lp;MONITORINFO mi={sizeof mi};GetMonitorInfoW(MonitorFromRect(r,MONITOR_DEFAULTTONEAREST),&mi);arrange(HIWORD(wp),mi.rcWork,r->left,r->top,0);}
  return 0;}
 case WM_COMMAND:{
  if(!ready||on)break;
  int id=LOWORD(wp);
  if(id==100||id==101){if(HIWORD(wp)==EN_CHANGE)update();else refresh();break;}
  if(HIWORD(wp)!=BN_CLICKED)break;
  if(id==AUTHOR||id==GROUPLINK){
   if((INT_PTR)ShellExecuteW(h,L"open",url[id-AUTHOR],NULL,NULL,SW_SHOWNORMAL)<=32){
    feedback=-1;wcscpy(status,L"无法打开链接，请检查默认浏览器设置。");refresh();
   }
  }else if(id==110||id==111)browse(id-110);
  else if(id>=200&&id<230){
   int a=(id-200)/10,j=id%10;if(j>3)break;
   if(a==2)mission=j;else if(a==1)phone=j;else sub=j;CheckRadioButton(h,200+10*a,203+10*a,id);
   update();
  }else if(id==FONTCHECK){InvalidateRect(fonts,NULL,FALSE);update();}
  else if(id==SHADOWCHECK){InvalidateRect(shadowCheck,NULL,FALSE);update();}
  else if(id==INSTALLALL)startWork();
  return 0;}
 case WM_APP+1:if(on&&wp<COUNT(steps)){stageNo=(int)wp;wcscpy(status,steps[wp]);refresh();}return 0;
 case WM_APP+2:
  locked(0);feedback=wp?1:-1;
  wcscpy(status,wp?((subPick||msgPick||missionPick)?L"所选项目安装成功。游戏语言请选择简体中文。":(shadowPick?L"字体包安装成功，已选择投影字幕。":L"字体包安装成功，已选择常规字幕。")):(problem?problem:L"安装失败，请检查 VODKA 目录和文件权限。"));
  refresh();return 0;
 case WM_CLOSE:if(on){MessageBeep(MB_ICONINFORMATION);return 0;}DestroyWindow(h);return 0;
 case WM_DESTROY:
  DeleteObject(coast);DeleteObject(mark);DeleteObject(fieldBrush);
  for(int i=0;i<7;i++)DeleteObject(typeface[i]);
  PostQuitMessage(0);return 0;
 }
 return DefWindowProcW(h,m,wp,lp);
}
int WINAPI wWinMain(HINSTANCE inst,HINSTANCE prev,LPWSTR arg,int cmd){
 (void)prev;(void)cmd;
 SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
 DWORD n=GetModuleFileNameW(NULL,root,W);if(!n||n>=W-120)return 1;parent(root);
 if(!_wcsicmp(arg,L"--source")){Path p;join(p,root,L"Source" SIGN L".zip");return extractAsset(107,p)?0:1;}
 INITCOMMONCONTROLSEX c={sizeof c,ICC_STANDARD_CLASSES};InitCommonControlsEx(&c);
 WNDCLASSEXW cl={0};cl.cbSize=sizeof cl;cl.hInstance=inst;cl.lpfnWndProc=mainProc;
 cl.lpszClassName=L"VILocalizationSetup";cl.hCursor=LoadCursor(NULL,IDC_ARROW);
 cl.hIcon=LoadImageW(inst,MAKEINTRESOURCEW(1),IMAGE_ICON,GetSystemMetrics(SM_CXICON),GetSystemMetrics(SM_CYICON),LR_SHARED);
 cl.hIconSm=LoadImageW(inst,MAKEINTRESOURCEW(1),IMAGE_ICON,GetSystemMetrics(SM_CXSMICON),GetSystemMetrics(SM_CYSMICON),LR_SHARED);
 if(!RegisterClassExW(&cl))return 1;
 window=CreateWindowExW(0,cl.lpszClassName,L"GTA6字体包安装器",STYLE,CW_USEDEFAULT,CW_USEDEFAULT,CW,CH,NULL,NULL,inst,NULL);
 if(!window)return 1;
 BOOL dark=TRUE;COLORREF title=PAPER;
 DwmSetWindowAttribute(window,20,&dark,sizeof dark);
 DwmSetWindowAttribute(window,35,&title,sizeof title);
 fieldBrush=CreateSolidBrush(FIELD);
 coast=LoadImageW(inst,MAKEINTRESOURCEW(2),IMAGE_BITMAP,0,0,LR_CREATEDIBSECTION);
 mark=LoadImageW(inst,MAKEINTRESOURCEW(3),IMAGE_BITMAP,0,0,LR_CREATEDIBSECTION);
 links[0]=control(AUTHOR,L"k7Ysh5A_4.1.制作",BS_PUSHBUTTON|WS_TABSTOP|WS_GROUP,0);
 links[1]=control(GROUPLINK,L"加群219743502",BS_PUSHBUTTON|WS_TABSTOP|WS_GROUP,0);
 for(int i=0;i<2;i++){
  editbox[i]=control(100+i,L"",ES_AUTOHSCROLL|WS_TABSTOP|WS_GROUP,1);
  choose[i]=control(110+i,L"浏览…",BS_PUSHBUTTON|WS_TABSTOP|WS_GROUP,0);
 }
 fonts=control(FONTCHECK,L"安装字体包",BS_AUTOCHECKBOX|WS_TABSTOP|WS_GROUP|WS_CLIPSIBLINGS,0);
 shadowCheck=control(SHADOWCHECK,L"投影字幕",BS_AUTOCHECKBOX|WS_TABSTOP|WS_GROUP|WS_CLIPSIBLINGS,0);
 SendMessageW(fonts,BM_SETCHECK,BST_CHECKED,0);
 SendMessageW(shadowCheck,BM_SETCHECK,BST_CHECKED,0);
 for(int i=0;i<3;i++){
  for(int j=0;j<4;j++)choice[i][j]=control(200+i*10+j,modes[j],BS_AUTORADIOBUTTON|(j?0:WS_GROUP|WS_TABSTOP),0);
  CheckRadioButton(window,200+10*i,203+10*i,200+10*i);
 }
 go=control(INSTALLALL,L"安装",BS_PUSHBUTTON|WS_TABSTOP|WS_GROUP,0);
 MONITORINFO mi={sizeof mi};GetMonitorInfoW(MonitorFromWindow(window,MONITOR_DEFAULTTONEAREST),&mi);
 arrange(GetDpiForWindow(window),mi.rcWork,0,0,1);
 ready=1;update();ShowWindow(window,SW_SHOWNORMAL);UpdateWindow(window);SetFocus(editbox[0]);
 MSG msg;
 while(GetMessageW(&msg,NULL,0,0)>0){
  if(msg.message==WM_KEYDOWN&&msg.wParam==VK_RETURN){
   HWND focus=GetFocus();if(focus==go||focus==fonts||focus==shadowCheck||focus==choose[0]||focus==choose[1]||focus==links[0]||focus==links[1])SendMessageW(focus,BM_CLICK,0,0);continue;
  }
  if(!IsDialogMessageW(window,&msg)){TranslateMessage(&msg);DispatchMessageW(&msg);}
 }
 return 0;
}

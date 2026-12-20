/*
 * windowrules - where windows can be moved and sized, what is redrawn and
 * reported when that uncovers something, and when IDCMP_MOUSEMOVE is sent
 *
 *   WindowRules m    MoveWindow()/SizeWindow() and the screen's title bar
 *   WindowRules s    size limits with and without a sizing gadget
 *   WindowRules u    uncovering parts of another window
 *   WindowRules i    interactive: lists the messages (R: ReportMouse, Q: quit)
 *
 * The program only prints what it sees; tests/drivers/intuition_gtest.cpp
 * compares the output with that of AmigaOS 3.1 (windowrules_ref.h).  Only V33
 * calls are used: built with -mcrt=nix13 it also runs on a real 1.3.  A second
 * argument names an output file.
 */
#include <exec/types.h>
#include <intuition/intuition.h>
#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/graphics.h>
#include <proto/dos.h>
#include <stdio.h>
struct IntuitionBase *IntuitionBase = NULL; struct GfxBase *GfxBase = NULL;
static struct PropInfo pc = {AUTOKNOB|FREEHORIZ,0,0,0x2000,0x2000}, pd = {AUTOKNOB|FREEHORIZ,0,0,0x2000,0x2000};
static struct Image ic, id; static WORD box[] = {0,0,61,0,61,15,0,15,0,0};
static struct Border bd = {0,0,1,0,JAM1,5,box,NULL};
static struct Gadget gd = {NULL,180,50,90,14,GADGHCOMP,GADGIMMEDIATE|RELVERIFY|FOLLOWMOUSE,PROPGADGET,(APTR)&id,NULL,NULL,0,(APTR)&pd,4,NULL},
 gc = {&gd,20,50,90,14,GADGHCOMP,GADGIMMEDIATE|RELVERIFY,PROPGADGET,(APTR)&ic,NULL,NULL,0,(APTR)&pc,3,NULL},
 gb = {&gc,180,20,60,14,GADGHCOMP,GADGIMMEDIATE|RELVERIFY|FOLLOWMOUSE,BOOLGADGET,(APTR)&bd,NULL,NULL,0,NULL,2,NULL},
 ga = {&gb,20,20,60,14,GADGHCOMP,GADGIMMEDIATE|RELVERIFY,BOOLGADGET,(APTR)&bd,NULL,NULL,0,NULL,1,NULL};
static struct NewWindow nw = {100,40,300,100,-1,-1,MOUSEMOVE|MOUSEBUTTONS|GADGETDOWN|GADGETUP|RAWKEY,
 WINDOWDRAG|WINDOWDEPTH|ACTIVATE|SMART_REFRESH,&ga,NULL,(UBYTE *)"WinRules",NULL,NULL,0,0,0,0,WBENCHSCREEN};
static struct Window *w, *b; static FILE *f;
static void mv(int dx,int dy){ int i; WORD x=w->LeftEdge,y=w->TopEdge; MoveWindow(w,dx,dy); for(i=0;i<6;i++) WaitTOF();
 fprintf(f,"move %d,%d from %d,%d -> %d,%d\n",dx,dy,x,y,w->LeftEdge,w->TopEdge); fflush(f); }
static void sz(int dx,int dy){ int i; WORD x=w->Width,y=w->Height; SizeWindow(w,dx,dy); for(i=0;i<6;i++) WaitTOF();
 fprintf(f,"size %d,%d from %d,%d -> %d,%d at %d,%d\n",dx,dy,x,y,w->Width,w->Height,w->LeftEdge,w->TopEdge); fflush(f); }
static int px(int x,int y){ return (int)ReadPixel(&(b?b:w)->WScreen->RastPort,x,y); }
static void st(char *what){ struct IntuiMessage *m; int n=0,i,k; static const WORD p[][2]={{62,62},{120,62},{62,100},{120,100},{150,120}}; /* border, title, border, inside, inside */
 for(i=0;i<15;i++) WaitTOF();
 while((m=(struct IntuiMessage*)GetMsg(b->UserPort))){ if(m->Class==REFRESHWINDOW) n++; fputc(m->Class==REFRESHWINDOW?'R':m->Class==NEWSIZE?'N':'?',f); ReplyMsg((struct Message*)m); }
 fprintf(f,"%-12s refresh msgs %d flag %d pens",what,n,(b->WLayer->Flags&LAYERREFRESH)?1:0); for(k=0;k<5;k++) fprintf(f," %d",px(p[k][0],p[k][1]));
 BeginRefresh(b); SetAPen(b->RPort,3); RectFill(b->RPort,10,15,200,70); EndRefresh(b,TRUE);
 fprintf(f," after"); for(k=0;k<5;k++) fprintf(f," %d",px(p[k][0],p[k][1])); fprintf(f,"\n"); fflush(f); }
int main(int argc,char **argv){
 int t, n=0; ULONG lc=0; APTR li=NULL; WORD wx,wy; struct IntuiMessage *m; BOOL inter = argc>1 && argv[1][0]=='i';
 f=argc>2?fopen(argv[2],"w"):stdout; if(!f) return 20;
 IntuitionBase=(struct IntuitionBase*)OpenLibrary((UBYTE*)"intuition.library",33); GfxBase=(struct GfxBase*)OpenLibrary((UBYTE*)"graphics.library",33);
 if(argc>1&&argv[1][0]=='u'){ int k;
  nw.FirstGadget=NULL;
  for(k=0;k<2;k++){ nw.LeftEdge=60; nw.TopEdge=60; nw.Width=220; nw.Height=80; nw.Flags=WINDOWDRAG|WINDOWDEPTH|(k?SMART_REFRESH:SIMPLE_REFRESH); nw.IDCMPFlags=REFRESHWINDOW|NEWSIZE; nw.Title=(UBYTE*)"Below";
   b=OpenWindow(&nw); Delay(10); SetAPen(b->RPort,3); RectFill(b->RPort,10,15,200,70); fprintf(f,"-- below is %s\n",k?"smart":"simple"); st("opened");
   nw.LeftEdge=30; nw.TopEdge=40; nw.Width=150; nw.Height=90; nw.Flags=WINDOWDRAG|WINDOWDEPTH|SMART_REFRESH; nw.IDCMPFlags=0; nw.Title=(UBYTE*)"Above"; w=OpenWindow(&nw); st("covered");
   MoveWindow(w,200,0); st("move away"); MoveWindow(w,-200,0); st("move back"); WindowToBack(w); st("to back"); WindowToFront(w); st("to front");
   SizeWindow(w,-100,-60); st("shrink"); SizeWindow(w,100,60); st("grow"); SizeWindow(b,30,20); st("size below"); MoveWindow(b,5,5); st("move below"); MoveWindow(b,-5,-5); st("and back"); CloseWindow(w); st("close"); CloseWindow(b); Delay(10); }
  fprintf(f,"done\n"); if(f!=stdout) fclose(f); return 0; }
 if(argc>1&&argv[1][0]=='s'){
  int k; nw.FirstGadget=NULL; nw.LeftEdge=10; nw.TopEdge=20;
  for(k=0;k<4;k++){ nw.Flags=WINDOWDRAG|WINDOWDEPTH|SMART_REFRESH|((k&1)?WINDOWSIZING:0); nw.MinWidth=(k&2)?200:0; nw.MinHeight=(k&2)?80:0; nw.MaxWidth=(k&2)?350:0; nw.MaxHeight=(k&2)?130:0;
   w=OpenWindow(&nw); if(!w) return 20; fprintf(f,"sizing %d limits given %d: min %d,%d max %u,%u\n",k&1,k>>1,w->MinWidth,w->MinHeight,(UWORD)w->MaxWidth,(UWORD)w->MaxHeight);
   sz(20,10); sz(100,60); sz(-60,-30); sz(-200,-100); CloseWindow(w); Delay(10); }
  fprintf(f,"done\n"); if(f!=stdout) fclose(f); return 0; }
 if(!inter){ nw.TopEdge=0; nw.LeftEdge=100; }
 w=OpenWindow(&nw); if(!w) return 20;
 fprintf(f,"screen %dx%d bar %d window %d,%d %dx%d\n",w->WScreen->Width,w->WScreen->Height,w->WScreen->BarHeight,w->LeftEdge,w->TopEdge,w->Width,w->Height); fflush(f);
 if(!inter){
  static const WORD xs[]={2,5,50,90,99,100,150,250,399,400,500,600,637};
  int i,y;
  Delay(25); mv(40,60); Delay(25);
  /* the title bar and the background the window uncovered */
  for(y=0;y<14;y+=3){ fprintf(f,"row %d:",y); for(i=0;i<13;i++) fprintf(f," %d",px(xs[i],y)); fprintf(f,"\n"); }
  mv(-40,-60); mv(20,10); mv(150,0); mv(0,50); mv(-50,-20);
  mv(1000,0); mv(0,1000); mv(-1000,0); mv(0,-1000); mv(1000,1000); mv(-1000,-1000); mv(50,30);
  sz(50,20); sz(1000,0); sz(0,1000); sz(-30,-10);
 } else {
  wx=w->LeftEdge; wy=w->TopEdge;
  for(t=0;t<50*60;t++){
   while((m=(struct IntuiMessage*)GetMsg(w->UserPort))){
    ULONG c=m->Class; UWORD code=m->Code; APTR ia=m->IAddress; WORD x=m->MouseX,y=m->MouseY; ReplyMsg((struct Message*)m);
    if(c!=lc||ia!=li||c!=MOUSEMOVE){ if(n>1) fprintf(f,"  (several)\n"); n=0;
     fprintf(f,"class %lx code %x iaddr %s at %d,%d\n",c,c==MOUSEMOVE?0:code,ia==(APTR)&ga?"plain":ia==(APTR)&gb?"follow":ia==(APTR)&gc?"prop":ia==(APTR)&gd?"propfollow":ia==(APTR)w?"window":ia?"other":"0",x,y); }
    n++; lc=c; li=ia; fflush(f);
    if(c==RAWKEY&&code==0x13){ Forbid(); ReportMouse(TRUE,w); Permit(); fprintf(f,"reportmouse on flags %lx\n",w->Flags&REPORTMOUSE); }
    if(c==RAWKEY&&code==0x10) t=50*60;
   }
   if(w->LeftEdge!=wx||w->TopEdge!=wy){ wx=w->LeftEdge; wy=w->TopEdge; fprintf(f,"window now %d,%d\n",wx,wy); fflush(f); }
   Delay(1);
  } }
 fprintf(f,"done\n"); CloseWindow(w); if(f!=stdout) fclose(f); return 0; }

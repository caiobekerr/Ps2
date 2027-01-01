/* Backrooms PS2 - frontend do PS2 (gsKit + libpad). NAO TESTADO em PS2/PCSX2. */
#include <kernel.h>
#include <sifrpc.h>
#include <loadfile.h>
#include <stdio.h>
#include <string.h>
#include <gsKit.h>
#include <dmaKit.h>
#include <libpad.h>
#include "core.h"

static GSGLOBAL *gs;
static int nrect=0;
static int SX=2, SY=2;             /* escala 320x224 -> 640x448 */
static char padbuf[256] __attribute__((aligned(64)));
static BkGame G;

static void rect(int x0,int y0,int x1,int y1,unsigned char r,unsigned char g,unsigned char b){
  gsKit_prim_sprite(gs,(float)(x0*SX),(float)(y0*SY),(float)(x1*SX),(float)(y1*SY),1,
                    GS_SETREG_RGBAQ(r,g,b,0x80,0x00));
  if(++nrect>=1200){ gsKit_queue_exec(gs); nrect=0; }   /* evita estourar a fila DMA */
}

static void init_gfx(void){
  gs=gsKit_init_global();
  gs->PSM=GS_PSM_CT16; gs->PSMZ=GS_PSMZ_16S;
  gs->ZBuffering=GS_SETTING_OFF; gs->DoubleBuffering=GS_SETTING_ON;
  gs->PrimAlphaEnable=GS_SETTING_OFF;
  dmaKit_init(D_CTRL_RELE_OFF,D_CTRL_MFD_OFF,D_CTRL_STS_UNSPEC,D_CTRL_STD_OFF,D_CTRL_RCYC_8,1<<DMA_CHANNEL_GIF);
  dmaKit_chan_init(DMA_CHANNEL_GIF);
  gsKit_init_screen(gs);
  gsKit_mode_switch(gs,GS_ONESHOT);
  SX=gs->Width/RW; SY=gs->Height/RH; if(SX<1)SX=1; if(SY<1)SY=1;
}

static void init_pad(void){
  SifInitRpc(0);
  SifLoadModule("rom0:SIO2MAN",0,NULL);
  SifLoadModule("rom0:PADMAN",0,NULL);
  padInit(0);
  padPortOpen(0,0,padbuf);
  int tries=0; int st;
  while(((st=padGetState(0,0))!=PAD_STATE_STABLE && st!=PAD_STATE_FINDCTP1) && tries++<200) ;
  padSetMainMode(0,0,PAD_MMODE_DUALSHOCK,PAD_MMODE_LOCK);
}

static float axis(unsigned char v){ float f=((int)v-128)/128.f; if(f>-0.2f&&f<0.2f) return 0; return f; }

int main(void){
  init_gfx(); init_pad();
  unsigned seed=7; bk_init(&G,seed);
  unsigned frames=0, prevbtn=0;
  for(;;){
    struct padButtonStatus b; unsigned btn=0; float fwd=0,str=0,turn=0; int run=0;
    if(padGetState(0,0)==PAD_STATE_STABLE && padRead(0,0,&b)!=0){
      btn=0xffff^b.btns;
      fwd=-axis(b.ljoy_v); str=axis(b.ljoy_h); turn=axis(b.rjoy_h);
      if(btn&PAD_UP) fwd=1; if(btn&PAD_DOWN) fwd=-1;
      if(btn&PAD_LEFT) turn=-1; if(btn&PAD_RIGHT) turn=1;
      run=(btn&(PAD_CROSS|PAD_R1))?1:0;
      if((btn&PAD_START)&&!(prevbtn&PAD_START)&&G.state){ seed+=13; bk_init(&G,seed); }
    }
    prevbtn=btn;
    bk_update(&G,1.0f/60.0f,fwd,str,turn,run);   /* passo fixo 1/60 (NTSC); em PAL ajuste p/ 1/50 */
    nrect=0;
    gsKit_clear(gs,GS_SETREG_RGBAQ(0,0,0,0x80,0x00));
    bk_render(&G,rect);
    bk_hud_text(&G,rect);
    gsKit_queue_exec(gs);
    gsKit_sync_flip(gs);
    frames++;
  }
  return 0;
}

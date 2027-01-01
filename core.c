#include "core.h"
#include <math.h>
#include <string.h>

static unsigned rnd(BkGame *g){ g->rng = g->rng*1664525u + 1013904223u; return g->rng>>8; }
static float frnd(BkGame *g){ return (rnd(g)&0xFFFF)/65535.0f; }
static int solid(BkGame *g,float x,float y){ int i=(int)x,j=(int)y; if(i<0||j<0||i>=MAP_W||j>=MAP_H) return 1; return g->map[j][i]==1; }

/* labirinto de salas: celulas de 2x2 em grade, paredes entre elas, portas aleatorias */
static void gen_map(BkGame *g){
  int i,j; memset(g->map,1,sizeof g->map);
  /* grade de 15x15 "salas" (celulas impares) conectadas por backtracker iterativo */
  int stack[400][2],sp=0; int vis[16][16]; memset(vis,0,sizeof vis);
  int cx=0,cy=0; vis[0][0]=1; g->map[1][1]=0; stack[sp][0]=0; stack[sp][1]=0; sp++;
  while(sp>0){
    cx=stack[sp-1][0]; cy=stack[sp-1][1];
    int dirs[4][2]={{1,0},{-1,0},{0,1},{0,-1}},cand[4],nc=0,d;
    for(d=0;d<4;d++){int nx=cx+dirs[d][0],ny=cy+dirs[d][1]; if(nx>=0&&ny>=0&&nx<15&&ny<15&&!vis[ny][nx]) cand[nc++]=d;}
    if(!nc){ sp--; continue; }
    d=cand[rnd(g)%nc]; int nx=cx+dirs[d][0],ny=cy+dirs[d][1]; vis[ny][nx]=1;
    g->map[ny*2+1][nx*2+1]=0; g->map[cy*2+1+dirs[d][1]][cx*2+1+dirs[d][0]]=0;
    stack[sp][0]=nx; stack[sp][1]=ny; sp++;
  }
  /* abre salas grandes e remove paredes aleatorias para ficar menos labirinto e mais Backrooms */
  for(int n=0;n<40;n++){ int rx=2+rnd(g)%12*2, ry=2+rnd(g)%12*2; for(j=-1;j<=2;j++)for(i=-1;i<=2;i++){ int x=rx+i,y=ry+j; if(x>0&&y>0&&x<MAP_W-1&&y<MAP_H-1) g->map[y][x]=0; } }
  for(int n=0;n<70;n++){ int x=2+rnd(g)%(MAP_W-4), y=2+rnd(g)%(MAP_H-4); g->map[y][x]=0; }
  /* pilares */
  for(int n=0;n<25;n++){ int x=2+rnd(g)%(MAP_W-4), y=2+rnd(g)%(MAP_H-4); if((x&1)==0&&(y&1)==0) g->map[y][x]=1; }
  g->map[1][1]=0; g->map[1][2]=0; g->map[2][1]=0; g->map[2][2]=0;
}

static int free_cell(BkGame *g,int i,int j){ return i>0&&j>0&&i<MAP_W-1&&j<MAP_H-1&&g->map[j][i]==0; }

void bk_init(BkGame *g, unsigned seed){
  memset(g,0,sizeof *g); g->rng = seed? seed:12345u; gen_map(g);
  g->p.x=1.5f; g->p.y=1.5f; g->p.a=0.7f; g->p.stamina=1.f; g->p.hp=100;
  /* itens: celulas livres espalhadas, longe do inicio */
  for(int k=0;k<N_ITEMS;k++){ int t=0,i,j; do{ i=2+rnd(g)%(MAP_W-4); j=2+rnd(g)%(MAP_H-4); t++; }while((!free_cell(g,i,j)||(i+j)<14)&&t<500);
    g->items[k].x=i+.5f; g->items[k].y=j+.5f; g->items[k].on=1; }
  /* saida: celula livre mais distante do inicio, vira porta */
  int bi=MAP_W-3,bj=MAP_H-3,bd=-1; for(int j=1;j<MAP_H-1;j++)for(int i=1;i<MAP_W-1;i++) if(g->map[j][i]==0){ int d=(i-1)*(i-1)+(j-1)*(j-1); if(d>bd){bd=d;bi=i;bj=j;} }
  g->exitx=bi+.5f; g->exity=bj+.5f;
  /* monstro: longe do jogador */
  int t=0,i,j; do{ i=2+rnd(g)%(MAP_W-4); j=2+rnd(g)%(MAP_H-4); t++; }while((!free_cell(g,i,j)||(i+j)<20)&&t<500);
  g->m.x=i+.5f; g->m.y=j+.5f; g->m.tx=g->m.x; g->m.ty=g->m.y; g->m.active=1; g->msg=1; g->msgT=6.f;
}

static int los(BkGame *g,float x0,float y0,float x1,float y1){ float dx=x1-x0,dy=y1-y0,d=sqrtf(dx*dx+dy*dy); int n=(int)(d/.25f)+1; for(int k=1;k<n;k++){ float f=(float)k/n; if(solid(g,x0+dx*f,y0+dy*f)) return 0; } return 1; }

void bk_update(BkGame *g,float dt,float fwd,float strafe,float turn,int run){
  if(g->state) return;
  g->t+=dt; g->hurt-=dt; if(g->hurt<0) g->hurt=0; if(g->msgT>0) g->msgT-=dt;
  g->p.a += turn*2.4f*dt;
  float sp=1.9f; int canrun = run && g->p.stamina>0.02f && (fwd!=0||strafe!=0);
  if(canrun){ sp=3.6f; g->p.stamina-=dt*.28f; } else { g->p.stamina+=dt*.16f; if(g->p.stamina>1.f) g->p.stamina=1.f; }
  float ca=cosf(g->p.a), sa=sinf(g->p.a);
  float vx=(ca*fwd - sa*strafe)*sp*dt, vy=(sa*fwd + ca*strafe)*sp*dt; const float r=.22f;
  float nx=g->p.x+vx; if(!solid(g,nx+(vx>0?r:-r),g->p.y-r)&&!solid(g,nx+(vx>0?r:-r),g->p.y+r)) g->p.x=nx;
  float ny=g->p.y+vy; if(!solid(g,g->p.x-r,ny+(vy>0?r:-r))&&!solid(g,g->p.x+r,ny+(vy>0?r:-r))) g->p.y=ny;
  /* itens */
  for(int k=0;k<N_ITEMS;k++) if(g->items[k].on){ float dx=g->items[k].x-g->p.x,dy=g->items[k].y-g->p.y; if(dx*dx+dy*dy<.45f){ g->items[k].on=0; g->got++; g->p.hp=g->p.hp+20>100?100:g->p.hp+20; g->p.stamina=1.f; g->msg=2; g->msgT=2.5f; } }
  /* saida */
  { float dx=g->exitx-g->p.x,dy=g->exity-g->p.y; if(dx*dx+dy*dy<.5f){ if(g->got>=N_ITEMS) g->state=1; else { g->msg=3; g->msgT=2.f; } } }
  /* monstro: se ve o jogador, corre atras (ate 2.6 m/s); senao vagueia entre pontos */
  BkMon *m=&g->m; float dx=g->p.x-m->x,dy=g->p.y-m->y,d=sqrtf(dx*dx+dy*dy);
  int sees = d<9.f && los(g,m->x,m->y,g->p.x,g->p.y);
  float mx,my,ms;
  if(sees){ mx=g->p.x; my=g->p.y; ms=2.3f+0.25f*g->got; m->wait=0; } else { mx=m->tx; my=m->ty; ms=1.1f;
    float ddx=mx-m->x,ddy=my-m->y; if(ddx*ddx+ddy*ddy<.3f||m->wait<0){ int i,j,t=0; do{ i=1+rnd(g)%(MAP_W-2); j=1+rnd(g)%(MAP_H-2); t++; }while(!free_cell(g,i,j)&&t<200); m->tx=i+.5f; m->ty=j+.5f; m->wait=8.f; } m->wait-=dt; }
  { float ddx=mx-m->x,ddy=my-m->y,dd=sqrtf(ddx*ddx+ddy*ddy); if(dd>.01f){ float sx=ddx/dd*ms*dt, sy=ddy/dd*ms*dt;
      if(!solid(g,m->x+sx,m->y)) m->x+=sx; else if(!sees) m->wait=-1.f;
      if(!solid(g,m->x,m->y+sy)) m->y+=sy; else if(!sees) m->wait=-1.f; } }
  if(d<.6f && g->hurt<=0.f){ g->p.hp-=34; g->hurt=1.2f; g->msg=4; g->msgT=1.5f; if(g->p.hp<=0) g->state=2; }
}

/* ---------- renderizacao por raycasting, saida via callback de retangulos ---------- */
static float zbuf[RW];
static float clampf(float v,float a,float b){ return v<a?a:(v>b?b:v); }

void bk_render(BkGame *g, bk_rect_fn rect){
  int x,i; float flick = 0.88f + 0.12f*sinf(g->t*23.f)*sinf(g->t*7.f); if(sinf(g->t*1.7f)>.985f) flick=.45f;
  /* teto e chao em faixas (profundidade falsa) */
  for(i=0;i<8;i++){ float f=(float)i/8.f; float k=(0.55f+0.45f*(1.f-f))*flick;
    rect(0,i*(RH/16),RW,(i+1)*(RH/16),(unsigned char)(170*k),(unsigned char)(160*k),(unsigned char)(110*k)); }
  for(i=0;i<8;i++){ float f=(float)i/8.f; float k=(0.35f+0.65f*f)*flick;
    rect(0,RH/2+i*(RH/16),RW,RH/2+(i+1)*(RH/16),(unsigned char)(120*k),(unsigned char)(100*k),(unsigned char)(50*k)); }
  float dirx=cosf(g->p.a),diry=sinf(g->p.a),plx=-diry*.66f,ply=dirx*.66f;
  for(x=0;x<RW;x++){
    float cam=2.f*x/RW-1.f,rx=dirx+plx*cam,ry=diry+ply*cam;
    int mx=(int)g->p.x,my=(int)g->p.y; float ddx=rx==0?1e30f:fabsf(1.f/rx),ddy=ry==0?1e30f:fabsf(1.f/ry),sx,sy,sdx,sdy; int stx,sty,side=0,hit=0,cell=0;
    if(rx<0){stx=-1;sdx=(g->p.x-mx)*ddx;}else{stx=1;sdx=(mx+1.f-g->p.x)*ddx;}
    if(ry<0){sty=-1;sdy=(g->p.y-my)*ddy;}else{sty=1;sdy=(my+1.f-g->p.y)*ddy;}
    (void)sx;(void)sy; int steps=0;
    while(!hit&&steps<64){ if(sdx<sdy){sdx+=ddx;mx+=stx;side=0;}else{sdy+=ddy;my+=sty;side=1;} steps++; if(mx<0||my<0||mx>=MAP_W||my>=MAP_H){hit=1;cell=1;break;} if(g->map[my][mx]==1){hit=1;cell=1;} }
    float dist = side==0 ? (sdx-ddx) : (sdy-ddy); if(dist<.05f) dist=.05f; zbuf[x]=dist;
    int lh=(int)(RH/dist); int y0=RH/2-lh/2,y1=RH/2+lh/2; if(y0<0)y0=0; if(y1>RH)y1=RH;
    float wx = side==0 ? g->p.y+dist*ry : g->p.x+dist*rx; wx-=floorf(wx);
    float stripe = (((int)(wx*8.f))&1)? 1.f : .93f;          /* papel de parede listrado */
    float fog = clampf(1.f-dist/14.f,0.12f,1.f); float k=(side?0.72f:1.f)*stripe*fog*flick*1.05f;
    float base = (wx>.46f&&wx<.54f)? .8f : 1.f;               /* rodape/junta */
    rect(x,y0,x+1,y1,(unsigned char)clampf(225*k*base,0,255),(unsigned char)clampf(205*k*base,0,255),(unsigned char)clampf(100*k*base,0,255));
    (void)cell;
  }
  /* sprites: itens (losango azul) , saida (retangulo verde) e monstro (silhueta) ordenados por distancia (simples) */
  struct { float x,y; int kind; float d; } sp[N_ITEMS+2]; int ns=0;
  for(i=0;i<N_ITEMS;i++) if(g->items[i].on){ sp[ns].x=g->items[i].x; sp[ns].y=g->items[i].y; sp[ns].kind=0; ns++; }
  sp[ns].x=g->exitx; sp[ns].y=g->exity; sp[ns].kind=1; ns++;
  sp[ns].x=g->m.x; sp[ns].y=g->m.y; sp[ns].kind=2; ns++;
  for(i=0;i<ns;i++){ float dx=sp[i].x-g->p.x,dy=sp[i].y-g->p.y; sp[i].d=dx*dx+dy*dy; }
  for(int a=0;a<ns;a++)for(int b=a+1;b<ns;b++) if(sp[b].d>sp[a].d){ {float tx_=sp[a].x,ty_=sp[a].y,td_=sp[a].d;int tk_=sp[a].kind;sp[a].x=sp[b].x;sp[a].y=sp[b].y;sp[a].d=sp[b].d;sp[a].kind=sp[b].kind;sp[b].x=tx_;sp[b].y=ty_;sp[b].d=td_;sp[b].kind=tk_;} }
  float inv=1.f/(plx*diry-dirx*ply);
  for(i=0;i<ns;i++){
    float dx=sp[i].x-g->p.x,dy=sp[i].y-g->p.y;
    float tx=inv*(diry*dx-dirx*dy), ty=inv*(-ply*dx+plx*dy);       /* ty = profundidade */
    if(ty<=.15f) continue;
    int scx=(int)((RW/2)*(1.f+tx/ty)); int h=(int)(RH/ty), w=h;
    float fog=clampf(1.f-ty/11.f,0.f,1.f)*flick;
    int kind=sp[i].kind; int hh = kind==0? h/4 : h; int ww = kind==0? h/4 : (kind==2? h/3: h/2);
    int yb = kind==0? RH/2+h/5 : RH/2+h/2;                           /* base do sprite */
    int ytop=yb-hh, ybot=yb;
    for(int cx=scx-ww/2; cx<scx+ww/2; cx++){ if(cx<0||cx>=RW||ty>=zbuf[cx]) continue;
      float u=(float)(cx-(scx-ww/2))/ww; int a0=ytop,a1=ybot;
      if(kind==0){ float dd=fabsf(u-.5f)*2.f; int hv=(int)(hh*(1.f-dd)); int mid=(ytop+ybot)/2-(int)(sinf(g->t*3.f)*3); a0=mid-hv/2; a1=mid+hv/2;
        rect(cx,a0,cx+1,a1,(unsigned char)(80*fog+30),(unsigned char)(190*fog+30),(unsigned char)(255*fog)); }
      else if(kind==1){ if(u<.12f||u>.88f){ rect(cx,a0,cx+1,a1,(unsigned char)(30*fog),(unsigned char)(140*fog),(unsigned char)(50*fog)); }
        else { rect(cx,a0,cx+1,a1,(unsigned char)(60*fog),(unsigned char)(255*fog),(unsigned char)(110*fog)); } }
      else { float body = (u>.2f&&u<.8f)?1.f:(u>.1f&&u<.9f&&((cx&1)==0)?1.f:0.f); if(body==0.f) continue;
        int top=ytop+hh/12; rect(cx,top,cx+1,ybot,(unsigned char)(14*fog+4),(unsigned char)(10*fog+4),(unsigned char)(16*fog+6));
        if(u>.3f&&u<.4f) rect(cx,ytop+hh/6,cx+1,ytop+hh/6+h/14,255,255,230);   /* olhos */
        if(u>.6f&&u<.7f) rect(cx,ytop+hh/6,cx+1,ytop+hh/6+h/14,255,255,230); }
    }
  }
  /* efeito de dano: moldura vermelha */
  if(g->hurt>0){ int a=(int)(120*g->hurt/1.2f); (void)a; rect(0,0,RW,6,200,20,20); rect(0,RH-6,RW,RH,200,20,20); rect(0,0,6,RH,200,20,20); rect(RW-6,0,RW,RH,200,20,20); }
  /* HUD: itens coletados (quadradinhos), stamina e vida */
  for(i=0;i<N_ITEMS;i++) rect(8+i*12,8,16+i*12,16,i<g->got?60:50,i<g->got?190:50,i<g->got?255:50);
  rect(8,RH-18,8+(int)(80*g->p.stamina),RH-12,230,220,90);
  rect(8,RH-10,8+(int)(0.8f*g->p.hp),RH-4,220,50,50);
}

/* ---------- fonte 5x7 simples (maiusculas, numeros e poucos simbolos), desenhada com retangulos ---------- */
static const char *GL[]={
"A","01110 10001 10001 11111 10001 10001 10001","B","11110 10001 10001 11110 10001 10001 11110","C","01110 10001 10000 10000 10000 10001 01110",
"D","11110 10001 10001 10001 10001 10001 11110","E","11111 10000 10000 11110 10000 10000 11111","F","11111 10000 10000 11110 10000 10000 10000",
"G","01110 10001 10000 10111 10001 10001 01111","H","10001 10001 10001 11111 10001 10001 10001","I","01110 00100 00100 00100 00100 00100 01110",
"J","00111 00010 00010 00010 00010 10010 01100","K","10001 10010 10100 11000 10100 10010 10001","L","10000 10000 10000 10000 10000 10000 11111",
"M","10001 11011 10101 10101 10001 10001 10001","N","10001 11001 10101 10011 10001 10001 10001","O","01110 10001 10001 10001 10001 10001 01110",
"P","11110 10001 10001 11110 10000 10000 10000","Q","01110 10001 10001 10001 10101 10010 01101","R","11110 10001 10001 11110 10100 10010 10001",
"S","01111 10000 10000 01110 00001 00001 11110","T","11111 00100 00100 00100 00100 00100 00100","U","10001 10001 10001 10001 10001 10001 01110",
"V","10001 10001 10001 10001 10001 01010 00100","W","10001 10001 10001 10101 10101 11011 10001","X","10001 10001 01010 00100 01010 10001 10001",
"Y","10001 10001 01010 00100 00100 00100 00100","Z","11111 00001 00010 00100 01000 10000 11111",
"0","01110 10011 10101 10101 11001 10001 01110","1","00100 01100 00100 00100 00100 00100 01110","2","01110 10001 00001 00110 01000 10000 11111",
"3","11110 00001 00001 01110 00001 00001 11110","4","00010 00110 01010 10010 11111 00010 00010","5","11111 10000 11110 00001 00001 10001 01110",
"6","00110 01000 10000 11110 10001 10001 01110","7","11111 00001 00010 00100 01000 01000 01000","8","01110 10001 10001 01110 10001 10001 01110",
"9","01110 10001 10001 01111 00001 00010 01100","!","00100 00100 00100 00100 00100 00000 00100","/","00001 00010 00010 00100 01000 01000 10000",
"-","00000 00000 00000 11111 00000 00000 00000",".","00000 00000 00000 00000 00000 01100 01100",0};

void bk_text(bk_rect_fn rect,int x,int y,const char *s,int sc,unsigned char r,unsigned char g,unsigned char b){
  for(;*s;s++){ if(*s==' '){ x+=6*sc; continue; }
    for(int k=0;GL[k];k+=2) if(GL[k][0]==*s){ const char *p=GL[k+1]; for(int row=0;row<7;row++){ for(int col=0;col<5;col++){ if(p[row*6+col]=='1') rect(x+col*sc,y+row*sc,x+col*sc+sc,y+row*sc+sc,r,g,b); } } break; }
    x+=6*sc; }
}

/* textos de mensagens e telas finais */
void bk_hud_text(BkGame *g,bk_rect_fn rect){
  char buf[16]; buf[0]='0'+g->got; buf[1]='/'; buf[2]='0'+N_ITEMS; buf[3]=0;
  bk_text(rect,80,8,buf,1,255,255,255);
  if(g->msgT>0&&!g->state){ const char *t="";
    if(g->msg==1) t="ACHE 5 AGUAS DE AMENDOA E A SAIDA VERDE"; else if(g->msg==2) t="AGUA DE AMENDOA!"; else if(g->msg==3) t="PEGUE TODAS AS AGUAS ANTES"; else if(g->msg==4) t="A ENTIDADE TE PEGOU!";
    int n=0; while(t[n]) n++; bk_text(rect,RW/2-n*3,RH-40,t,1,255,250,200); }
  if(g->state==1){ rect(40,70,RW-40,150,10,60,20); bk_text(rect,92,90,"VOCE ESCAPOU!",2,120,255,150); bk_text(rect,90,122,"START PARA JOGAR",1,255,255,255); }
  if(g->state==2){ rect(40,70,RW-40,150,60,10,10); bk_text(rect,100,90,"VOCE MORREU",2,255,110,110); bk_text(rect,90,122,"START PARA REINICIAR",1,255,255,255); }
}

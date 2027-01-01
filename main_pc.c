/* Teste no PC: renderiza quadros para arquivos PPM (sem janela) e roda simulacoes do nucleo */
#include "core.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
static unsigned char fb[RH][RW][3];
static void rect(int x0,int y0,int x1,int y1,unsigned char r,unsigned char g,unsigned char b){
  if(x0<0)x0=0;if(y0<0)y0=0;if(x1>RW)x1=RW;if(y1>RH)y1=RH;
  for(int y=y0;y<y1;y++)for(int x=x0;x<x1;x++){fb[y][x][0]=r;fb[y][x][1]=g;fb[y][x][2]=b;}
}
static void dump(const char*fn){FILE*f=fopen(fn,"wb");fprintf(f,"P6\n%d %d\n255\n",RW,RH);fwrite(fb,1,sizeof fb,f);fclose(f);}
int main(int argc,char**argv){
  static BkGame g; unsigned seed=argc>1?atoi(argv[1]):7; bk_init(&g,seed);
  /* mapa ascii */
  for(int j=0;j<MAP_H;j++){for(int i=0;i<MAP_W;i++){char c=g.map[j][i]?'#':'.';
     if((int)g.p.x==i&&(int)g.p.y==j)c='P';else if((int)g.exitx==i&&(int)g.exity==j)c='E';else if((int)g.m.x==i&&(int)g.m.y==j)c='M';
     for(int k=0;k<N_ITEMS;k++)if(g.items[k].on&&(int)g.items[k].x==i&&(int)g.items[k].y==j)c='o';putchar(c);}putchar('\n');}
  /* BFS: itens e saida alcancaveis? */
  int dist[MAP_H][MAP_W];for(int j=0;j<MAP_H;j++)for(int i=0;i<MAP_W;i++)dist[j][i]=-1;
  int q[MAP_W*MAP_H][2],h=0,t=0;q[t][0]=1;q[t][1]=1;t++;dist[1][1]=0;
  while(h<t){int x=q[h][0],y=q[h][1];h++;int d[4][2]={{1,0},{-1,0},{0,1},{0,-1}};for(int k=0;k<4;k++){int nx=x+d[k][0],ny=y+d[k][1];if(nx>=0&&ny>=0&&nx<MAP_W&&ny<MAP_H&&!g.map[ny][nx]&&dist[ny][nx]<0){dist[ny][nx]=dist[y][x]+1;q[t][0]=nx;q[t][1]=ny;t++;}}}
  int ok=1;for(int k=0;k<N_ITEMS;k++){int d=dist[(int)g.items[k].y][(int)g.items[k].x];printf("item%d dist=%d\n",k,d);if(d<0)ok=0;}
  int de=dist[(int)g.exity][(int)g.exitx];printf("saida dist=%d\nmonstro dist=%d\n",de,dist[(int)g.m.y][(int)g.m.x]);if(de<0)ok=0;
  printf("ALCANCAVEL=%d\n",ok);
  bk_render(&g,rect);bk_hud_text(&g,rect);dump("f0.ppm");
  g.p.a=0.0f;bk_update(&g,.016f,0,0,0,0);g.state=1;bk_render(&g,rect);bk_hud_text(&g,rect);dump("f1.ppm");g.state=0;
  /* simulacao: jogador anda reto e gira por 120 s sem explodir; verifica que nao entra em parede */
  int walls=0;float minx=99;for(int n=0;n<120*60;n++){bk_update(&g,1/60.f,1,0,(n/90)%3==0?.8f:(n/70)%2?-.4f:0,1);if(g.state==2){bk_init(&g,seed+n);}
    int i=(int)g.p.x,j=(int)g.p.y;if(g.map[j][i]==1)walls++;int mi=(int)g.m.x,mj=(int)g.m.y;if(g.map[mj][mi]==1)walls+=1000;}
  printf("passos_em_parede=%d\n",walls);
  return 0;}

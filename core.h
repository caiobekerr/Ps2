/* Backrooms PS2 - nucleo do jogo (C puro, sem dependencia de plataforma) */
#ifndef BK_CORE_H
#define BK_CORE_H
#define RW 320            /* largura interna de renderizacao */
#define RH 224            /* altura interna */
#define MAP_W 32
#define MAP_H 32
#define N_ITEMS 5

typedef void (*bk_rect_fn)(int x0,int y0,int x1,int y1,unsigned char r,unsigned char g,unsigned char b);

typedef struct { float x,y,a; float stamina; int hp; } BkPlayer;
typedef struct { float x,y; int on; } BkItem;
typedef struct { float x,y; float tx,ty; float wait; int active; } BkMon;

typedef struct {
  unsigned char map[MAP_H][MAP_W];   /* 0 livre, 1 parede, 2 porta de saida */
  BkPlayer p; BkItem items[N_ITEMS]; BkMon m;
  int got; int state;               /* 0 jogando, 1 venceu, 2 morreu */
  float t; float hurt; float msgT; int msg; unsigned rng;
  float exitx, exity;
} BkGame;

void bk_init(BkGame *g, unsigned seed);
void bk_update(BkGame *g, float dt, float fwd, float strafe, float turn, int run);
void bk_render(BkGame *g, bk_rect_fn rect);
void bk_text(bk_rect_fn rect,int x,int y,const char *s,int sc,unsigned char r,unsigned char g,unsigned char b);
void bk_hud_text(BkGame *g,bk_rect_fn rect);
#endif

#include <stdio.h>
#include <string.h>
#include <assert.h>
#include "game.h"

static void init_player(Player *p)
{
  memset(p, 0, sizeof(*p));
  p->x = 0.0f; p->y = 0.0f; p->yaw = 0.0f;
  p->hp = 100.0f; p->maxhp = 100.0f; p->sta = 50.0f;
  p->rolling = 0;
}

static void init_enemy(Enemy *e, int type, float x, float y)
{
  memset(e, 0, sizeof(*e));
  e->alive = 1;
  e->type = type;
  e->hp = 40.0f;
  e->x = x; e->y = y;
  e->yaw = 0.0f;
  e->state = 0;
  e->cd = 0.0f;
}

int main(void)
{
  Enemy e;
  Player p;

  init_player(&p);
  init_enemy(&e, 0, 200.0f, 0.0f);
  enemy_ai_update(&e, &p, 0.1f);
  assert(e.state == 1);

  init_player(&p);
  init_enemy(&e, 0, 60.0f, 0.0f);
  e.state = 1;
  e.cd = 0.0f;
  enemy_ai_update(&e, &p, 0.1f);
  assert(e.state == 2);
  assert(e.windup > 0.0f);

  init_player(&p);
  init_enemy(&e, 0, 60.0f, 0.0f);
  e.state = 2;
  e.windup = 0.05f;
  enemy_ai_update(&e, &p, 0.1f);
  assert(e.state == 3);
  assert(e.strike > 0.0f);

  init_player(&p);
  init_enemy(&e, 0, 50.0f, 0.0f);
  e.state = 3;
  e.strike = 0.16f;
  e.yaw = atan2f(p.x - e.x, -(p.y - e.y));
  game_state = GS_GAMEPLAY;
  enemy_ai_update(&e, &p, 0.2f);
  assert(p.hp < 100.0f);
  assert(e.state == 4);

  init_player(&p);
  init_enemy(&e, 0, 60.0f, 0.0f);
  e.state = 4;
  e.recover = 0.05f;
  enemy_ai_update(&e, &p, 0.1f);
  assert(e.state == 1);
  assert(e.cd > 0.0f);

  init_player(&p);
  init_enemy(&e, 0, 60.0f, 0.0f);
  e.state = 5;
  e.hurt = 0.05f;
  enemy_ai_update(&e, &p, 0.1f);
  assert(e.state == 0);

  init_player(&p);
  p.dead = 1;
  init_enemy(&e, 0, 60.0f, 0.0f);
  e.state = 3;
  enemy_ai_update(&e, &p, 0.1f);
  assert(e.state == 0);

  init_player(&p);
  init_enemy(&e, 0, 60.0f, 0.0f);
  e.alive = 0;
  e.state = 6;
  e.vx = 10.0f;
  e.vy = 0.0f;
  enemy_ai_update(&e, &p, 0.1f);
  assert(!e.alive);
  assert(e.state == 6);

  printf("enemy AI tests: PASS\n");
  return 0;
}

#include <stdio.h>
#include <string.h>
#include <assert.h>
#include "game.h"

int main(void)
{
  Enemy e;
  Player p;
  int before_hp;

  memset(&p, 0, sizeof(p));
  p.x = 0.0f; p.y = 0.0f; p.yaw = 0.0f; p.hp = 100.0f;

  memset(&e, 0, sizeof(e));
  e.alive = 1; e.hp = 40.0f; e.type = 0;
  e.x = 0.0f; e.y = -60.0f; e.yaw = 0.0f;
  before_hp = (int)e.hp;
  combat_strike(&p, &e, 1);
  assert(e.hp == before_hp - 26);
  assert(e.hurt > 0.0f);
  assert(e.state == 5);
  assert(e.vy < 0.0f);

  memset(&e, 0, sizeof(e));
  e.alive = 1; e.hp = 20.0f; e.type = 1;
  e.x = 0.0f; e.y = -40.0f; e.yaw = 0.0f;
  game_state = GS_GAMEPLAY;
  combat_strike(&p, &e, 1);
  assert(!e.alive);
  assert(e.state == 6);
  assert(game_state == GS_ENDING);

  memset(&e, 0, sizeof(e));
  e.alive = 1; e.hp = 40.0f; e.type = 0;
  e.x = 0.0f; e.y = 90.0f; e.yaw = 0.0f;
  before_hp = (int)e.hp;
  game_state = GS_GAMEPLAY;
  combat_strike(&p, &e, 1);
  assert((int)e.hp == before_hp);
  assert(e.alive);

  memset(&e, 0, sizeof(e));
  e.alive = 1; e.hp = 40.0f; e.type = 0;
  e.x = 0.0f; e.y = -200.0f; e.yaw = 0.0f;
  before_hp = (int)e.hp;
  combat_strike(&p, &e, 1);
  assert((int)e.hp == before_hp);

  printf("combat tests: PASS\n");
  return 0;
}

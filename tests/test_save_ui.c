#include <stdio.h>
#include <string.h>
#include <assert.h>
#include "game.h"

static Input make_input(int start, int back, int potion, int attack, int roll, float my)
{
  Input in;
  memset(&in, 0, sizeof(in));
  in.start = start;
  in.back = back;
  in.potion = potion;
  in.attack = attack;
  in.roll = roll;
  in.my = my;
  return in;
}

static void step(float dt, Input in)
{
  game_frame(dt, &in, 0);
}

int main(void)
{
  Input in;

  remove("ashen_slot0.sav");
  remove("ashen_slot1.sav");
  remove("ashen_slot2.sav");

  /* save slot selection flow */
  game_init();
  in = make_input(1, 0, 0, 0, 0, 0.0f);
  step(0.016f, in);
  in = make_input(0, 0, 0, 0, 0, 0.0f);
  step(0.016f, in);
  assert(game_get_state() == GS_GAMEPLAY);

  in = make_input(0, 1, 0, 0, 0, 0.0f);
  step(0.016f, in);
  in = make_input(0, 0, 0, 0, 0, 0.0f);
  step(0.016f, in);
  assert(game_get_state() == GS_PAUSE);

  in = make_input(0, 1, 0, 0, 0, 0.0f);
  step(0.016f, in);
  in = make_input(0, 0, 0, 0, 0, 0.0f);
  step(0.016f, in);
  assert(game_get_state() == GS_SAVE_SELECT);
  assert(game_get_save_slot() == 0);

  in = make_input(0, 0, 0, 0, 0, 1.0f);
  step(0.016f, in);
  in = make_input(0, 0, 0, 0, 0, 0.0f);
  step(0.016f, in);
  assert(game_get_save_slot() == 1);

  in = make_input(1, 0, 0, 0, 0, 0.0f);
  step(0.016f, in);
  in = make_input(0, 0, 0, 0, 0, 0.0f);
  step(0.016f, in);
  assert(game_get_state() == GS_PAUSE);
  assert(save_exists(1));
  assert(strstr(game_get_save_msg(), "SAVED SLOT 1") != NULL);

  /* load slot selection flow */
  game_init();
  in = make_input(0, 0, 1, 0, 0, 0.0f);
  step(0.016f, in);
  in = make_input(0, 0, 0, 0, 0, 0.0f);
  step(0.016f, in);
  assert(game_get_state() == GS_LOAD_SELECT);
  assert(game_get_save_slot() == 0);

  in = make_input(0, 0, 0, 0, 0, 1.0f);
  step(0.016f, in);
  in = make_input(0, 0, 0, 0, 0, 0.0f);
  step(0.016f, in);
  assert(game_get_save_slot() == 1);

  in = make_input(1, 0, 0, 0, 0, 0.0f);
  step(0.016f, in);
  in = make_input(0, 0, 0, 0, 0, 0.0f);
  step(0.016f, in);
  assert(game_get_state() == GS_GAMEPLAY || game_get_state() == GS_ENDING);
  assert(strstr(game_get_save_msg(), "LOADED SLOT 1") != NULL);

  /* loading an empty slot reports failure and returns to title */
  game_init();
  in = make_input(0, 0, 1, 0, 0, 0.0f);
  step(0.016f, in);
  in = make_input(0, 0, 0, 0, 0, 0.0f);
  step(0.016f, in);
  in = make_input(0, 0, 0, 0, 0, 1.0f);
  step(0.016f, in);
  in = make_input(0, 0, 0, 0, 0, 0.0f);
  step(0.016f, in);
  in = make_input(0, 0, 0, 0, 0, 1.0f);
  step(0.016f, in);
  in = make_input(0, 0, 0, 0, 0, 0.0f);
  step(0.016f, in);
  assert(game_get_save_slot() == 2);

  in = make_input(1, 0, 0, 0, 0, 0.0f);
  step(0.016f, in);
  in = make_input(0, 0, 0, 0, 0, 0.0f);
  step(0.016f, in);
  assert(game_get_state() == GS_TITLE);
  assert(strstr(game_get_save_msg(), "NO SAVE IN SLOT 2") != NULL);

  /* cancel returns to previous screen */
  game_init();
  in = make_input(0, 0, 1, 0, 0, 0.0f);
  step(0.016f, in);
  in = make_input(0, 0, 0, 0, 0, 0.0f);
  step(0.016f, in);
  assert(game_get_state() == GS_LOAD_SELECT);
  in = make_input(0, 0, 0, 0, 1, 0.0f);
  step(0.016f, in);
  in = make_input(0, 0, 0, 0, 0, 0.0f);
  step(0.016f, in);
  assert(game_get_state() == GS_TITLE);

  printf("save UI tests: PASS\\n");
  return 0;
}

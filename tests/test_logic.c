#include <stdio.h>
#include <string.h>
#include <assert.h>
#include "game.h"
#include "npc_life.h"
#include "world_events.h"

/* Host-side definitions for symbols owned by game.c. */
Player player;
float game_time = 0.0f;

static void reset_player(void)
{
  memset(&player, 0, sizeof(player));
  player.x = 10.0f;
  player.y = 20.0f;
  player.yaw = 1.0f;
  player.hp = player.maxhp = 100.0f;
  player.sta = 50.0f;
  player.potions = 2.0f;
}

int main(void)
{
  remove("ashen_slot0.sav");
  remove("ashen_slot1.sav");
  remove("ashen_slot2.sav");
  /* inventory basics */
  inv_clear();
  assert(inv_add(ITEM_POTION, 3) == 1);
  assert(inv_count_item(ITEM_POTION) == 3);
  assert(inv_add(ITEM_POTION, 2) == 1);
  assert(inv_count_item(ITEM_POTION) == 5);
  assert(inv_remove(ITEM_POTION, 4) == 1);
  assert(inv_count_item(ITEM_POTION) == 1);
  assert(inv_remove(ITEM_POTION, 5) == 0);
  assert(player_gold == 0);

  /* quest flow */
  quest_init();
  assert(!quest_is_active(0));
  quest_start(0);
  assert(quest_is_active(0));
  quest_set_progress(0, 1);
  assert(quest_is_complete(0));

  /* save capture / validate / round trip */
  reset_player();
  game_time = 12.5f;
  npc_life_init();
  world_events_init();
  world_events_trigger(WE_MARKET, 0, 1, 100.0f, 200.0f, 5.0f);
  inv_clear();
  inv_add(ITEM_POTION, 7);
  inv_add(ITEM_SWORD_IRON, 1);
  quest_init();
  quest_start(1);
  quest_set_progress(1, 1);

  {
    SaveData s;
    SaveData out;
    save_capture(&s);
    assert(s.version == SAVE_VERSION);
    assert(s.player_x == player.x);
    assert(s.player_hp == player.hp);
    assert(s.playtime_seconds == 12);
    assert(s.zone_id == 0);
    assert(s.event_count == 1);
    assert(save_validate(&s));

    /* tampering must invalidate */
    s.player_hp = 999.0f;
    assert(!save_validate(&s));

    /* write / read round trip */
    assert(save_write(0) == 1);
    assert(save_read(0, &out) == 1);
    assert(out.player_x == 10.0f);
    assert(out.player_y == 20.0f);
    assert(out.gold == player_gold);
  }

  /* apply restores quest state */
  {
    SaveData out;
    assert(save_read(0, &out) == 1);
    player.x = 0.0f;
    player.hp = 1.0f;
    inv_clear();
    quest_init();
    save_apply(&out);
    assert(player.x == 10.0f);
    assert(player.hp == 100.0f);
    assert(inv_count_item(ITEM_POTION) == 7);
    assert(quest_is_complete(1));
    {
      float nx, ny, nw;
      npc_life_get_position(0, &nx, &ny, &nw);
      assert(nx == out.npc_x[0]);
      assert(world_events_count() == 1);
    }
  }

  /* boss defeat and playtime are persisted */
  game_time = 321.0f;
  quest_init();
  quest_start(4);
  quest_set_progress(4, 1);
  assert(quest_is_complete(4));
  {
    SaveData s2, out2;
    save_capture(&s2);
    assert(s2.boss_defeated == 1);
    assert(s2.playtime_seconds == 321);
    assert(save_validate(&s2));
    assert(save_write(1) == 1);
    assert(save_read(1, &out2) == 1);
    game_time = 0.0f;
    quest_init();
    assert(!quest_is_complete(4));
    save_apply(&out2);
    assert(game_time == 321.0f);
    assert(quest_is_complete(4));
  }

  /* slot validation and existence checks */
  {
    SaveData dummy;
    memset(&dummy, 0, sizeof(dummy));
    assert(save_write(-1) == 0);
    assert(save_write(SAVE_SLOT_COUNT) == 0);
    assert(save_read(-1, &dummy) == 0);
    assert(save_read(SAVE_SLOT_COUNT, &dummy) == 0);
    assert(save_exists(-1) == 0);
    assert(save_exists(SAVE_SLOT_COUNT) == 0);
    assert(save_exists(2) == 0);
    assert(save_write(2) == 1);
    assert(save_exists(2) == 1);
    assert(save_read(2, &dummy) == 1);
  }

  /* boss defeat is false when quest 4 is not complete */
  {
    SaveData s3;
    game_time = 10.0f;
    quest_init();
    save_capture(&s3);
    assert(s3.boss_defeated == 0);
    assert(s3.playtime_seconds == 10);
    assert(save_validate(&s3));
  }

  /* strengthened validation rejects corrupt fields, not just bad checksums */
  {
    SaveData bad;
    save_capture(&bad);
    bad.inv[0] = ITEM_POTION;
    bad.inv[1] = 0;
    bad.checksum = (unsigned int)save_compute_checksum(&bad);
    assert(!save_validate(&bad));

    save_capture(&bad);
    bad.quest_state[0] = 9;
    bad.checksum = (unsigned int)save_compute_checksum(&bad);
    assert(!save_validate(&bad));

    save_capture(&bad);
    bad.quest_progress[0] = 2;
    bad.checksum = (unsigned int)save_compute_checksum(&bad);
    assert(!save_validate(&bad));

    save_capture(&bad);
    bad.boss_defeated = 1;
    bad.quest_state[4] = Q_INACTIVE;
    bad.checksum = (unsigned int)save_compute_checksum(&bad);
    assert(!save_validate(&bad));

    save_capture(&bad);
    bad.player_x = -1.0f;
    bad.checksum = (unsigned int)save_compute_checksum(&bad);
    assert(!save_validate(&bad));

    save_capture(&bad);
    bad.player_hp = 1001.0f;
    bad.checksum = (unsigned int)save_compute_checksum(&bad);
    assert(!save_validate(&bad));

    save_capture(&bad);
    bad.playtime_seconds = -1;
    bad.checksum = (unsigned int)save_compute_checksum(&bad);
    assert(!save_validate(&bad));

    save_capture(&bad);
    bad.zone_id = 9;
    bad.checksum = (unsigned int)save_compute_checksum(&bad);
    assert(!save_validate(&bad));
  }

  printf("host logic tests: PASS\n");
  return 0;
}

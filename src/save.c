/* THE ASHEN KNIGHT — save / load. */
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "game.h"
#include "npc_life.h"
#include "world_events.h"

#if defined(__mips__)
#include <libmc.h>
#include <fcntl.h>
#endif

static void save_slot_name(int slot, char *buf, size_t size)
{
  snprintf(buf, size, "ashen_slot%d.sav", slot);
}

int save_compute_checksum(const SaveData *s)
{
  unsigned int c = 0x9e3779b9u;
  const unsigned char *p = (const unsigned char *)s;
  size_t n = sizeof(*s) - sizeof(s->checksum);
  size_t i;
  for (i = 0; i < n; i++) {
    c = c * 131u + p[i];
    c ^= c >> 13;
  }
  return (int)c;
}

int save_validate(const SaveData *s)
{
  int i;
  if (!s) return 0;
  if (s->version != SAVE_VERSION) return 0;
  if (s->checksum != (unsigned int)save_compute_checksum(s)) return 0;

  if (!isfinite(s->player_x) || !isfinite(s->player_y) ||
      !isfinite(s->player_z) || !isfinite(s->player_yaw) ||
      !isfinite(s->player_hp) || !isfinite(s->player_sta) ||
      !isfinite(s->player_potions))
    return 0;

  if (s->player_x < 0.0f || s->player_x > (float)WORLD_W) return 0;
  if (s->player_y < 0.0f || s->player_y > (float)WORLD_H) return 0;
  if (s->player_hp < 0.0f || s->player_hp > 1000.0f) return 0;
  if (s->player_sta < 0.0f || s->player_sta > 1000.0f) return 0;
  if (s->player_potions < 0.0f || s->player_potions > 64.0f) return 0;
  if (s->gold < 0 || s->gold > 1000000) return 0;
  if (s->boss_defeated != 0 && s->boss_defeated != 1) return 0;
  if (s->zone_id < 0 || s->zone_id > 3) return 0;
  if (s->playtime_seconds < 0 || s->playtime_seconds > 8640000) return 0;

  for (i = 0; i < INV_MAX; i++) {
    int id = s->inv[i * 2];
    int count = s->inv[i * 2 + 1];
    if (id < ITEM_NONE || id >= ITEM_ITEM_COUNT) return 0;
    if (count < 0 || count > 999) return 0;
    if (id == ITEM_NONE && count != 0) return 0;
    if (id != ITEM_NONE && count == 0) return 0;
  }

  for (i = 0; i < QUEST_COUNT; i++) {
    if (s->quest_state[i] < Q_INACTIVE || s->quest_state[i] > Q_FAILED)
      return 0;
    if (s->quest_progress[i] < 0 || s->quest_progress[i] > 1000000) return 0;
    if (s->quest_progress[i] > 1) return 0; /* all current quest targets are 1 */
  }

  if (s->boss_defeated) {
    if (s->quest_state[4] != Q_COMPLETE || s->quest_progress[4] != 1)
      return 0;
  } else if (s->quest_state[4] == Q_COMPLETE) {
    return 0;
  }

  /* living world: NPC state */
  for (i = 0; i < NPC_LIFE_COUNT; i++) {
    if (!isfinite(s->npc_x[i]) || !isfinite(s->npc_y[i]) || !isfinite(s->npc_yaw[i]))
      return 0;
    if (s->npc_x[i] < 0.0f || s->npc_x[i] > (float)WORLD_W) return 0;
    if (s->npc_y[i] < 0.0f || s->npc_y[i] > (float)WORLD_H) return 0;
    if (s->npc_state[i] < NPC_LIFE_IDLE || s->npc_state[i] > NPC_LIFE_ANGRY) return 0;
    if (s->npc_memory[i] < 0 || s->npc_memory[i] > 1000) return 0;
    if (s->npc_relation[i] < -100 || s->npc_relation[i] > 100) return 0;
  }

  /* living world: event queue */
  if (s->event_count < 0 || s->event_count > WORLD_EVENT_CAP) return 0;
  {
    int active_count = 0;
    for (i = 0; i < WORLD_EVENT_CAP; i++) {
      if (s->event_active[i] != 0 && s->event_active[i] != 1) return 0;
      if (s->event_type[i] < WE_NONE || s->event_type[i] > WE_CELEBRATION) return 0;
      if (s->event_npc_a[i] < -1 || s->event_npc_a[i] >= NPC_LIFE_COUNT) return 0;
      if (s->event_npc_b[i] < -1 || s->event_npc_b[i] >= NPC_LIFE_COUNT) return 0;
      if (!isfinite(s->event_x[i]) || !isfinite(s->event_y[i])) return 0;
      if (s->event_active[i]) {
        if (s->event_type[i] == WE_NONE) return 0;
        if (s->event_x[i] < 0.0f || s->event_x[i] > (float)WORLD_W) return 0;
        if (s->event_y[i] < 0.0f || s->event_y[i] > (float)WORLD_H) return 0;
        if (s->event_timer[i] < 0.0f || s->event_timer[i] > 1000.0f) return 0;
        active_count++;
      } else {
        if (s->event_type[i] != WE_NONE) return 0;
        if (s->event_timer[i] != 0.0f) return 0;
      }
    }
    if (active_count != s->event_count) return 0;
  }

  return 1;
}

void save_capture(SaveData *s)
{
  int i;
  if (!s) return;
  memset(s, 0, sizeof(*s));
  s->version = SAVE_VERSION;
  s->player_x = player.x;
  s->player_y = player.y;
  s->player_z = 0.0f;
  s->player_yaw = player.yaw;
  s->player_hp = player.hp;
  s->player_sta = player.sta;
  s->player_potions = player.potions;
  s->gold = player_gold;
  for (i = 0; i < INV_MAX; i++) {
    s->inv[i * 2] = inventory[i].id;
    s->inv[i * 2 + 1] = inventory[i].count;
  }
  for (i = 0; i < QUEST_COUNT; i++) {
    s->quest_state[i] = (int)quests[i].state;
    s->quest_progress[i] = quests[i].progress;
  }
  s->boss_defeated = quest_is_complete(4) ? 1 : 0;
  if (player.y < 1400.0f) s->zone_id = 0;
  else if (player.y < 2100.0f) s->zone_id = 1;
  else if (player.y < 3260.0f) s->zone_id = 2;
  else s->zone_id = 3;
  s->playtime_seconds = (int)game_time;
  npc_life_capture(s);
  world_events_capture(s);
  s->checksum = (unsigned int)save_compute_checksum(s);
}

void save_apply(const SaveData *s)
{
  int i;
  if (!s || !save_validate(s)) return;
  player.x = s->player_x;
  player.y = s->player_y;
  player.yaw = s->player_yaw;
  player.hp = s->player_hp;
  player.sta = s->player_sta;
  player.potions = s->player_potions;
  player_gold = s->gold;
  inv_clear();
  for (i = 0; i < INV_MAX; i++) {
    if (s->inv[i * 2] != ITEM_NONE)
      inv_add(s->inv[i * 2], s->inv[i * 2 + 1]);
  }
  quest_init();
  for (i = 0; i < QUEST_COUNT; i++) {
    quests[i].state = (QuestState)s->quest_state[i];
    quests[i].progress = s->quest_progress[i];
  }
  if (s->boss_defeated) quest_complete(4);
  game_time = (float)s->playtime_seconds;
  npc_life_apply(s);
  world_events_apply(s);
}

int save_exists(int slot)
{
  if (slot < 0 || slot >= SAVE_SLOT_COUNT) return 0;
#if defined(__mips__)
  {
    char name[64];
    int fd;
    mcInit(0);
    save_slot_name(slot, name, sizeof(name));
    fd = mcOpen(0, 0, name, O_RDONLY);
    if (fd < 0) return 0;
    mcClose(fd);
    return 1;
  }
#else
  {
    char name[64];
    FILE *f;
    save_slot_name(slot, name, sizeof(name));
    f = fopen(name, "rb");
    if (!f) return 0;
    fclose(f);
    return 1;
  }
#endif
}

int save_write(int slot)
{
  SaveData s;
  if (slot < 0 || slot >= SAVE_SLOT_COUNT) return 0;
  save_capture(&s);
#if defined(__mips__)
  {
    char name[64];
    int fd;
    mcInit(0);
    save_slot_name(slot, name, sizeof(name));
    fd = mcOpen(0, 0, name, O_WRONLY | O_CREAT | O_TRUNC);
    if (fd < 0) return 0;
    if (mcWrite(fd, &s, (int)sizeof(s)) != (int)sizeof(s)) {
      mcClose(fd);
      return 0;
    }
    mcClose(fd);
  }
#else
  {
    char name[64];
    FILE *f;
    save_slot_name(slot, name, sizeof(name));
    f = fopen(name, "wb");
    if (!f) return 0;
    if (fwrite(&s, sizeof(s), 1, f) != 1) {
      fclose(f);
      return 0;
    }
    fclose(f);
  }
#endif
  /* Read the slot back so a failed or partial card write is reported. */
  {
    SaveData check;
    if (!save_read(slot, &check)) return 0;
    if (memcmp(&check, &s, sizeof(s)) != 0) return 0;
  }
  return 1;
}

int save_read(int slot, SaveData *out)
{
  if (!out || slot < 0 || slot >= SAVE_SLOT_COUNT) return 0;
#if defined(__mips__)
  {
    char name[64];
    int fd, n;
    mcInit(0);
    save_slot_name(slot, name, sizeof(name));
    fd = mcOpen(0, 0, name, O_RDONLY);
    if (fd < 0) return 0;
    n = mcRead(fd, out, (int)sizeof(*out));
    mcClose(fd);
    if (n != (int)sizeof(*out)) return 0;
    if (!save_validate(out)) return 0;
    return 1;
  }
#else
  {
    char name[64];
    FILE *f;
    save_slot_name(slot, name, sizeof(name));
    f = fopen(name, "rb");
    if (!f) return 0;
    if (fread(out, sizeof(*out), 1, f) != 1) {
      fclose(f);
      return 0;
    }
    fclose(f);
    if (!save_validate(out)) return 0;
    return 1;
  }
#endif
}

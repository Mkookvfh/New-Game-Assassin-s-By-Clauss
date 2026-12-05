/* THE ASHEN KNIGHT — save / load. */
#include <stdio.h>
#include <string.h>
#include "game.h"

#if defined(__mips__)
#include <libmc.h>
#include <fcntl.h>
#endif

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
  if (!s) return 0;
  if (s->version != SAVE_VERSION) return 0;
  if (s->checksum != (unsigned int)save_compute_checksum(s)) return 0;
  if (s->player_hp < 0.0f || s->player_hp > 1000.0f) return 0;
  if (s->player_sta < 0.0f || s->player_sta > 1000.0f) return 0;
  if (s->boss_defeated != 0 && s->boss_defeated != 1) return 0;
  if (s->playtime_seconds < 0) return 0;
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
  s->playtime_seconds = (int)game_time;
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
}

int save_exists(int slot)
{
  if (slot < 0 || slot >= SAVE_SLOT_COUNT) return 0;
#if defined(__mips__)
  {
    char name[64];
    int fd;
    mcInit(0);
    snprintf(name, sizeof(name), "ashen_slot%d.sav", slot);
    fd = mcOpen(0, 0, name, O_RDONLY);
    if (fd < 0) return 0;
    mcClose(fd);
    return 1;
  }
#else
  {
    char name[64];
    FILE *f;
    snprintf(name, sizeof(name), "ashen_slot%d.sav", slot);
    f = fopen(name, "rb");
    if (!f) return 0;
    fclose(f);
    return 1;
  }
#endif
}

int save_write(int slot)
{
  if (slot < 0 || slot >= SAVE_SLOT_COUNT) return 0;
  SaveData s;
  save_capture(&s);
#if defined(__mips__)
  {
    char name[64];
    int fd;
    mcInit(0);
    snprintf(name, sizeof(name), "ashen_slot%d.sav", slot);
    fd = mcOpen(0, 0, name, O_WRONLY | O_CREAT | O_TRUNC);
    if (fd < 0) return 0;
    if (mcWrite(fd, &s, sizeof(s)) != (int)sizeof(s)) { mcClose(fd); return 0; }
    mcClose(fd);
    return 1;
  }
#else
  {
    char name[64];
    FILE *f;
    snprintf(name, sizeof(name), "ashen_slot%d.sav", slot);
    f = fopen(name, "wb");
    if (!f) return 0;
    if (fwrite(&s, sizeof(s), 1, f) != 1) { fclose(f); return 0; }
    fclose(f);
    return 1;
  }
#endif
}

int save_read(int slot, SaveData *out)
{
  if (!out || slot < 0 || slot >= SAVE_SLOT_COUNT) return 0;
#if defined(__mips__)
  {
    char name[64];
    int fd, n;
    mcInit(0);
    snprintf(name, sizeof(name), "ashen_slot%d.sav", slot);
    fd = mcOpen(0, 0, name, O_RDONLY);
    if (fd < 0) return 0;
    n = mcRead(fd, out, sizeof(*out));
    mcClose(fd);
    if (n != (int)sizeof(*out)) return 0;
    if (!save_validate(out)) return 0;
    return 1;
  }
#else
  {
    char name[64];
    FILE *f;
    snprintf(name, sizeof(name), "ashen_slot%d.sav", slot);
    f = fopen(name, "rb");
    if (!f) return 0;
    if (fread(out, sizeof(*out), 1, f) != 1) { fclose(f); return 0; }
    fclose(f);
    if (!save_validate(out)) return 0;
    return 1;
  }
#endif
}

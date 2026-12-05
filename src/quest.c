/* THE ASHEN KNIGHT — quest system. */
#include <string.h>
#include "game.h"

Quest quests[QUEST_COUNT];

static const char *quest_titles[QUEST_COUNT] = {
  "The Fallen Gate",
  "The Old Bridge",
  "Ashes of the Town",
  "The Harbour's Secret",
  "The Warden"
};

void quest_init(void)
{
  int i;
  memset(quests, 0, sizeof(quests));
  for (i = 0; i < QUEST_COUNT; i++) {
    quests[i].id = i;
    quests[i].state = Q_INACTIVE;
    quests[i].progress = 0;
    quests[i].target = 1;
    strncpy(quests[i].title, quest_titles[i], sizeof(quests[i].title) - 1);
  }
}

void quest_start(int id)
{
  if (id < 0 || id >= QUEST_COUNT) return;
  if (quests[id].state == Q_INACTIVE) {
    quests[id].state = Q_ACTIVE;
    quests[id].progress = 0;
  }
}

void quest_set_progress(int id, int progress)
{
  if (id < 0 || id >= QUEST_COUNT) return;
  if (quests[id].state != Q_ACTIVE) return;
  if (progress < 0) progress = 0;
  quests[id].progress = progress;
  if (progress >= quests[id].target) quest_complete(id);
}

void quest_complete(int id)
{
  if (id < 0 || id >= QUEST_COUNT) return;
  quests[id].state = Q_COMPLETE;
  quests[id].progress = quests[id].target;
}

void quest_fail(int id)
{
  if (id < 0 || id >= QUEST_COUNT) return;
  quests[id].state = Q_FAILED;
}

int quest_is_active(int id)
{
  if (id < 0 || id >= QUEST_COUNT) return 0;
  return quests[id].state == Q_ACTIVE;
}

int quest_is_complete(int id)
{
  if (id < 0 || id >= QUEST_COUNT) return 0;
  return quests[id].state == Q_COMPLETE;
}

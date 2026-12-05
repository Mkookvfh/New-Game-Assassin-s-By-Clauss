/* THE ASHEN KNIGHT - basic living-world event queue. */
#ifndef WORLD_EVENTS_H
#define WORLD_EVENTS_H

#include "game.h"

#ifndef WORLD_EVENT_CAP
#define WORLD_EVENT_CAP 8
#endif

typedef enum {
  WE_NONE = 0,
  WE_NPC_CHAT,
  WE_MARKET,
  WE_ALARM,
  WE_CELEBRATION
} WorldEventType;

typedef struct {
  int type;
  int npc_a;
  int npc_b;
  float x;
  float y;
  float timer;
  int active;
} WorldEvent;

void world_events_init(void);
void world_events_update(float dt);
int world_events_trigger(int type, int npc_a, int npc_b, float x, float y, float duration);
void world_events_clear(void);
int world_events_count(void);
void world_events_capture(SaveData *s);
void world_events_apply(const SaveData *s);

#endif

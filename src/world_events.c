/* THE ASHEN KNIGHT - basic world event queue. */
#include <string.h>
#include <math.h>
#include "game.h"
#include "npc_life.h"
#include "world_events.h"

static WorldEvent world_events[WORLD_EVENT_CAP];
static float next_event_t = 30.0f;

void world_events_init(void)
{
  memset(world_events, 0, sizeof(world_events));
  next_event_t = 30.0f;
}

void world_events_clear(void)
{
  memset(world_events, 0, sizeof(world_events));
}

int world_events_trigger(int type, int npc_a, int npc_b, float x, float y, float duration)
{
  int i;
  for (i = 0; i < WORLD_EVENT_CAP; i++) {
    if (!world_events[i].active) {
      world_events[i].type = type;
      world_events[i].npc_a = npc_a;
      world_events[i].npc_b = npc_b;
      world_events[i].x = x;
      world_events[i].y = y;
      world_events[i].timer = duration;
      world_events[i].active = 1;
      return 1;
    }
  }
  return 0;
}

void world_events_update(float dt)
{
  int i;
  for (i = 0; i < WORLD_EVENT_CAP; i++) {
    if (world_events[i].active) {
      world_events[i].timer -= dt;
      if (world_events[i].timer <= 0.0f) {
        world_events[i].active = 0;
        world_events[i].type = WE_NONE;
      }
    }
  }

  next_event_t -= dt;
  if (next_event_t <= 0.0f && game_time > 0.0f) {
    float x = 920.0f, y = 2520.0f;
    float x2 = x, y2 = y;
    npc_life_get_position(0, &x, &y, 0);
    npc_life_get_position(1, &x2, &y2, 0);
    world_events_trigger(WE_NPC_CHAT, 0, 1, (x + x2) * 0.5f, (y + y2) * 0.5f, 8.0f);
    next_event_t = 45.0f;
  }
}

int world_events_count(void)
{
  int i, n = 0;
  for (i = 0; i < WORLD_EVENT_CAP; i++)
    if (world_events[i].active) n++;
  return n;
}

void world_events_capture(SaveData *s)
{
  int i;
  if (!s) return;
  s->event_count = 0;
  for (i = 0; i < WORLD_EVENT_CAP; i++) {
    s->event_type[i] = world_events[i].type;
    s->event_npc_a[i] = world_events[i].npc_a;
    s->event_npc_b[i] = world_events[i].npc_b;
    s->event_x[i] = world_events[i].x;
    s->event_y[i] = world_events[i].y;
    s->event_timer[i] = world_events[i].timer;
    s->event_active[i] = world_events[i].active;
    if (world_events[i].active) s->event_count++;
  }
}

void world_events_apply(const SaveData *s)
{
  int i;
  if (!s) return;
  world_events_clear();
  for (i = 0; i < WORLD_EVENT_CAP; i++) {
    if (s->event_active[i]) {
      world_events[i].type = s->event_type[i];
      world_events[i].npc_a = s->event_npc_a[i];
      world_events[i].npc_b = s->event_npc_b[i];
      world_events[i].x = s->event_x[i];
      world_events[i].y = s->event_y[i];
      world_events[i].timer = s->event_timer[i];
      world_events[i].active = 1;
    }
  }
}

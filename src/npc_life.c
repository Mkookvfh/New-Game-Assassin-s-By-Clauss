/* THE ASHEN KNIGHT - lightweight living-world NPC simulation. */
#include <math.h>
#include <string.h>
#include "game.h"
#include "npc_life.h"
static float npc_dist2(float ax,float ay,float bx,float by){ float dx=ax-bx,dy=ay-by; return dx*dx+dy*dy; }

static const float npc_home_x[NPC_LIFE_COUNT] = { 872.0f, 962.0f, 1014.0f, 846.0f, 902.0f, 818.0f, 896.0f };
static const float npc_home_y[NPC_LIFE_COUNT] = { 2418.0f, 2562.0f, 2472.0f, 2664.0f, 1758.0f, 3372.0f, 3452.0f };
static const float npc_work_x[NPC_LIFE_COUNT] = { 930.0f, 1010.0f, 980.0f, 880.0f, 930.0f, 860.0f, 920.0f };
static const float npc_work_y[NPC_LIFE_COUNT] = { 2360.0f, 2500.0f, 2420.0f, 2600.0f, 1700.0f, 3300.0f, 3400.0f };
static const float npc_social_x[NPC_LIFE_COUNT] = { 920.0f, 920.0f, 920.0f, 920.0f, 920.0f, 920.0f, 920.0f };
static const float npc_social_y[NPC_LIFE_COUNT] = { 2520.0f, 2520.0f, 2520.0f, 2520.0f, 2520.0f, 2520.0f, 2520.0f };

static float npc_x[NPC_LIFE_COUNT];
static float npc_y[NPC_LIFE_COUNT];
static float npc_yaw[NPC_LIFE_COUNT];
static float npc_speed[NPC_LIFE_COUNT] = { 0.22f, 0.16f, 0.19f, 0.14f, 0.12f, 0.18f, 0.15f };
static float npc_target_x[NPC_LIFE_COUNT];
static float npc_target_y[NPC_LIFE_COUNT];
static int npc_state[NPC_LIFE_COUNT];
static int npc_memory[NPC_LIFE_COUNT];
static int npc_relation[NPC_LIFE_COUNT];
static int npc_update_accum[NPC_LIFE_COUNT];
static float npc_alert_t[NPC_LIFE_COUNT];
static int npc_frame_counter = 0;

static int npc_life_hour(void)
{
  int h = (int)(game_time / 30.0f) % 24;
  if (h < 0) h = 0;
  return h;
}

static void npc_set_target(int i, float x, float y)
{
  npc_target_x[i] = x;
  npc_target_y[i] = y;
}

static void npc_choose_schedule(int i, int hour)
{
  if (hour < 6) {
    npc_set_target(i, npc_home_x[i], npc_home_y[i]);
    npc_state[i] = NPC_LIFE_SLEEPING;
  } else if (hour < 8) {
    npc_set_target(i, npc_work_x[i], npc_work_y[i]);
    npc_state[i] = NPC_LIFE_WALKING;
  } else if (hour < 12) {
    npc_set_target(i, npc_work_x[i], npc_work_y[i]);
    npc_state[i] = NPC_LIFE_WORKING;
  } else if (hour < 13) {
    npc_set_target(i, npc_home_x[i], npc_home_y[i]);
    npc_state[i] = NPC_LIFE_EATING;
  } else if (hour < 17) {
    npc_set_target(i, npc_work_x[i], npc_work_y[i]);
    npc_state[i] = NPC_LIFE_WORKING;
  } else if (hour < 18) {
    npc_set_target(i, npc_home_x[i], npc_home_y[i]);
    npc_state[i] = NPC_LIFE_WALKING;
  } else if (hour < 20) {
    npc_set_target(i, npc_social_x[i], npc_social_y[i]);
    npc_state[i] = NPC_LIFE_SOCIALIZING;
  } else if (hour < 22) {
    npc_set_target(i, npc_home_x[i], npc_home_y[i]);
    npc_state[i] = NPC_LIFE_RELAXING;
  } else {
    npc_set_target(i, npc_home_x[i], npc_home_y[i]);
    npc_state[i] = NPC_LIFE_SLEEPING;
  }
}

void npc_life_init(void)
{
  int i;
  for (i = 0; i < NPC_LIFE_COUNT; i++) {
    npc_x[i] = npc_home_x[i];
    npc_y[i] = npc_home_y[i];
    npc_yaw[i] = 0.0f;
    npc_target_x[i] = npc_home_x[i];
    npc_target_y[i] = npc_home_y[i];
    npc_state[i] = NPC_LIFE_IDLE;
    npc_memory[i] = 0;
    npc_relation[i] = 0;
    npc_update_accum[i] = 0;
    npc_alert_t[i] = 0.0f;
  }
}

void npc_life_update(float dt)
{
  int i;
  int hour = npc_life_hour();
  npc_frame_counter++;
  for (i = 0; i < NPC_LIFE_COUNT; i++)
    if (npc_alert_t[i] > 0.0f) npc_alert_t[i] -= dt;

  for (i = 0; i < NPC_LIFE_COUNT; i++) {
    float dx, dy, dist, step;
    /* Simple LOD: update distant NPCs less often. */
    float pd = npc_dist2(npc_x[i], npc_y[i], player.x, player.y);
    int period = 1;
    if (pd > 1500.0f * 1500.0f) period = 4;
    else if (pd > 900.0f * 900.0f) period = 2;
    npc_update_accum[i]++;
    if (npc_update_accum[i] < period) continue;
    npc_update_accum[i] = 0;

    npc_choose_schedule(i, hour);

    dx = npc_target_x[i] - npc_x[i];
    dy = npc_target_y[i] - npc_y[i];
    dist = sqrtf(dx * dx + dy * dy + 0.0001f);
    if (dist > 3.0f) {
      step = npc_speed[i] * 60.0f * dt;
      if (step > dist) step = dist;
      npc_x[i] += dx / dist * step;
      npc_y[i] += dy / dist * step;
      npc_yaw[i] = atan2f(dy, dx);
      if (npc_state[i] != NPC_LIFE_INVESTIGATING && npc_state[i] != NPC_LIFE_AFRAID)
        npc_state[i] = NPC_LIFE_WALKING;
    }

    /* Perception: player proximity affects state, memory, and alert timers. */
    {
      float ppd = npc_dist2(npc_x[i], npc_y[i], player.x, player.y);
      if (ppd < 100.0f * 100.0f) {
        npc_memory[i]++;
        if (npc_memory[i] > 1000) npc_memory[i] = 1000;
        npc_alert_t[i] = 2.5f;
        npc_relation[i] -= 1;
        if (npc_relation[i] < -100) npc_relation[i] = -100;
      } else if (ppd < 260.0f * 260.0f) {
        npc_relation[i] += 1;
        if (npc_relation[i] > 100) npc_relation[i] = 100;
      }
      if (npc_alert_t[i] > 0.0f) {
        if (npc_relation[i] < -20) npc_state[i] = NPC_LIFE_AFRAID;
        else npc_state[i] = NPC_LIFE_INVESTIGATING;
      }
    }
  }
  (void)npc_frame_counter;
}

void npc_life_get_position(int index, float *x, float *y, float *yaw)
{
  if (index < 0 || index >= NPC_LIFE_COUNT) return;
  if (x) *x = npc_x[index];
  if (y) *y = npc_y[index];
  if (yaw) *yaw = npc_yaw[index];
}

int npc_life_get_state(int index)
{
  if (index < 0 || index >= NPC_LIFE_COUNT) return NPC_LIFE_IDLE;
  return npc_state[index];
}

void npc_life_capture(SaveData *s)
{
  int i;
  if (!s) return;
  for (i = 0; i < NPC_LIFE_COUNT; i++) {
    s->npc_x[i] = npc_x[i];
    s->npc_y[i] = npc_y[i];
    s->npc_yaw[i] = npc_yaw[i];
    s->npc_state[i] = npc_state[i];
    s->npc_memory[i] = npc_memory[i];
    s->npc_relation[i] = npc_relation[i];
  }
}

void npc_life_apply(const SaveData *s)
{
  int i;
  if (!s) return;
  for (i = 0; i < NPC_LIFE_COUNT; i++) {
    npc_x[i] = s->npc_x[i];
    npc_y[i] = s->npc_y[i];
    npc_yaw[i] = s->npc_yaw[i];
    npc_state[i] = s->npc_state[i];
    npc_memory[i] = s->npc_memory[i];
    npc_relation[i] = s->npc_relation[i];
    npc_target_x[i] = npc_x[i];
    npc_target_y[i] = npc_y[i];
    npc_alert_t[i] = 0.0f;
    npc_update_accum[i] = 0;
  }
}

const char *npc_life_state_name(int state)
{
  switch (state) {
    case NPC_LIFE_IDLE: return "IDLE";
    case NPC_LIFE_WALKING: return "WALKING";
    case NPC_LIFE_WORKING: return "WORKING";
    case NPC_LIFE_EATING: return "EATING";
    case NPC_LIFE_SOCIALIZING: return "SOCIALIZING";
    case NPC_LIFE_RELAXING: return "RELAXING";
    case NPC_LIFE_SLEEPING: return "SLEEPING";
    case NPC_LIFE_INVESTIGATING: return "INVESTIGATING";
    case NPC_LIFE_AFRAID: return "AFRAID";
    case NPC_LIFE_ANGRY: return "ANGRY";
    default: return "UNKNOWN";
  }
}

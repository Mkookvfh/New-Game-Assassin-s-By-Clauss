/* THE ASHEN KNIGHT - living world NPC simulation (host + PS2). */
#ifndef NPC_LIFE_H
#define NPC_LIFE_H

#ifndef NPC_LIFE_COUNT
#define NPC_LIFE_COUNT 7
#endif

typedef enum {
  NPC_LIFE_IDLE = 0,
  NPC_LIFE_WALKING,
  NPC_LIFE_WORKING,
  NPC_LIFE_EATING,
  NPC_LIFE_SOCIALIZING,
  NPC_LIFE_RELAXING,
  NPC_LIFE_SLEEPING,
  NPC_LIFE_INVESTIGATING,
  NPC_LIFE_AFRAID,
  NPC_LIFE_ANGRY
} NpcLifeState;

void npc_life_init(void);
void npc_life_update(float dt);
void npc_life_get_position(int index, float *x, float *y, float *yaw);
void npc_life_capture(SaveData *s);
void npc_life_apply(const SaveData *s);
int npc_life_get_state(int index);
const char *npc_life_state_name(int state);

#endif

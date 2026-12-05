/* THE ASHEN KNIGHT — PS2 homebrew, third-person action prototype.
 * game.h : shared types, the platform interface and the game entry point.
 *
 * Everything in this file is free of gsKit so the same scene code runs on the
 * PS2 and in the host preview renderer (tools/preview_host.c).
 */
#ifndef GAME_H
#define GAME_H

#include <math.h>

#define SCR_W 640
#define SCR_H 448

#define TILE 64
#define MAP_W 64
#define MAP_H 64
#define WORLD_W (MAP_W * TILE)
#define WORLD_H (MAP_H * TILE)

/* ---- material atlas (tools/gen_materials.py) -------------------------- */
enum {
  MAT_STONE, MAT_COBBLE, MAT_FLAG, MAT_PLANK,
  MAT_WATER0, MAT_WATER1, MAT_WATER2, MAT_WATER3,
  MAT_SLATE, MAT_LIME, MAT_IRON, MAT_BANNER,
  MAT_EARTH, MAT_MOSS, MAT_GOLD, MAT_DARK,
  MAT_COUNT
};
extern const unsigned char materials_atlas[];
#define MAT_ATLAS_W 256
#define MAT_ATLAS_H 256

#define MAT_NONE (-1)          /* untextured, colour only */

/* distance fog, tinted per zone by world.c / game.c */
extern float fog_r, fog_g, fog_b, fog_near, fog_far;
extern float game_time;

/* ---- ground tiles ----------------------------------------------------- */
enum { T_COBBLE, T_FLAG, T_PLANK, T_EARTH, T_MOSS, T_WATER, T_VOID };

/* ---- platform --------------------------------------------------------
 * tex: 0 = material atlas, 1 = soft shadow, 2 = radial glow.
 */
void plat_clear(int r, int g, int b);
/* cv, when non-NULL, points at n*3 bytes of per-vertex colour (r0,g0,b0,
 * r1,g1,b1, ...) for Gouraud (vertex-lit) shading; r/g/b are then ignored. */
void plat_tri(const float *sx, const float *sy, const float *u, const float *v,
              int n, int tex, int mat, int r, int g, int b, int a, int add,
              const unsigned char *cv);
void plat_rect(float x, float y, float w, float h, int r, int g, int b, int a);
void plat_text(float x, float y, float scale, const char *s, int r, int g, int b, int a);
void plat_present(void);

/* ---- small helpers ---------------------------------------------------- */
static inline float clampf(float v, float lo, float hi)
{
  return v < lo ? lo : (v > hi ? hi : v);
}
static inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
static inline float maxf(float a, float b) { return a > b ? a : b; }
static inline float minf(float a, float b) { return a < b ? a : b; }
static inline float wrap_pi(float a)
{
  while (a > 3.14159265f) a -= 6.28318531f;
  while (a < -3.14159265f) a += 6.28318531f;
  return a;
}

/* ---- world ------------------------------------------------------------ */
extern unsigned char tiles[MAP_H][MAP_W];
extern float water_time;

int tile_solid_at(float x, float y);
void world_gen(void);
void world_draw_ground(void);
void world_draw_props(void);

#define MAX_PROPS 520
enum {
  P_WALL, P_TOWER, P_GATE, P_BRAZIER, P_BARREL, P_CRATE,
  P_BOAT, P_HOUSE, P_BANNER, P_POST, P_STATUE, P_PIER, P_CART
};
typedef struct {
  short x, y, z;            /* base centre */
  short hw, hd, h;          /* half extents / height (collision + build) */
  unsigned char type, sub;
} Prop;
extern Prop props[MAX_PROPS];
extern int prop_count;
int prop_blocks(float x, float y, float r);

#define MAX_LIGHTS 28
typedef struct {
  float x, y, z, r;          /* position + radius */
  float cr, cg, cb, k;       /* colour and intensity */
  float phase;
} Light;
extern Light lights[MAX_LIGHTS];
extern int light_count;
void light_rgb(float x, float y, float z, float nx, float ny, float nz,
               float *r, float *g, float *b);
void light_add(float x, float y, float z, float r, float cr, float cg, float cb, float k);

/* per-frame lights that ride with the actors so they never read as
   silhouettes: cleared and refilled at the start of every frame */
void dyn_light_clear(void);
void dyn_light_add(float x, float y, float z, float r, float k, int cr, int cg, int cb);

/* ---- mesh builder (mesh.c) -------------------------------------------- */
typedef struct { float x, y, z; } V3;

typedef struct {
  float x[4], y[4], z[4];
  float u[4], v[4];
  unsigned char n, tex, mat, add, a, r, g, b;
  unsigned char gouraud;        /* use vc[] instead of the flat rgb */
  unsigned char vc[4][3];       /* per-vertex rgb for Gouraud shading */
} Face;

#define MAX_FACES 3400
extern Face faces[MAX_FACES];
extern int nfaces;

void mesh_reset(void);
void mesh_tint(int r, int g, int b);
void mesh_alpha(int a);
void mesh_additive(int on);
void mesh_unlit(int on);
void qface(int mat, float x0, float y0, float z0, float x1, float y1, float z1,
           float x2, float y2, float z2, float x3, float y3, float z3,
           float u0, float v0, float u1, float v1);
void qcell(int mat, float x0, float y0, float z0, float x1, float y1, float z1,
           float x2, float y2, float z2, float x3, float y3, float z3);
void tface(int mat, float x0, float y0, float z0, float x1, float y1, float z1,
           float x2, float y2, float z2, float u0, float v0, float u1, float v1,
           float u2, float v2);
void cell_rect(int mat, float *u0, float *v0, float *u1, float *v1);
void face_texture(int tex);          /* 0 atlas / 1 shadow / 2 glow */
void shadow_blob(float x, float y, float rx, float ry, int a);
void glow_billboard(float x, float y, float z, float size, int r, int g, int b, int a);
void light_pool(float x, float y, float r, int cr, int cg, int cb, int a);
void draw_faces(void);               /* project, sort far->near, emit */
extern float cam_fwd_x, cam_fwd_y, cam_fwd_z;
extern float cam_rgt_x, cam_rgt_y, cam_rgt_z;
extern float cam_up_x, cam_up_y, cam_up_z;

/* transforms */
typedef struct { float m[9]; float ox, oy, oz; } Xf;
Xf xf_id(void);
Xf xf_move(Xf p, float x, float y, float z);
Xf xf_rotx(Xf p, float a);
Xf xf_roty(Xf p, float a);
Xf xf_rotz(Xf p, float a);
Xf xf_pivot_rotx(Xf p, float a, float py, float pz);
V3 xf_pt(Xf f, float x, float y, float z);
void xf_box(Xf f, int mat, float cx, float cy, float cz,
            float hx, float hy, float hz, int caps);
/* quad in local space through a transform */
void mq(Xf f, int mat, float ax, float ay, float az, float bx, float by, float bz,
        float cx, float cy, float cz, float dx, float dy, float dz);

/* ---- camera / actors (game.c) ----------------------------------------- */
typedef struct {
  float x, y, z, yaw, pitch, dist, focal;
} Cam;
extern Cam cam;

int proj(float wx, float wy, float wz, float *sx, float *sy, float *dep);
void project_3d(float wx, float wy, float wz, float *sx, float *sy);

typedef struct {
  float x, y, z, yaw;
  float hp, maxhp, sta, potions;
  float anim;              /* gait phase */
  float atk_t, atk_stage;  /* combo clock */
  float roll_t, hurt_t, dead_t;
  float speed;
  int moving, running, rolling, attacking, dead, lock;
} Player;
extern Player player;

typedef struct {
  float x, y, yaw;
  float hp, maxhp;
  float anim, cd, windup, strike, recover, hurt, dead_t;
  float vx, vy;
  int state, type, flash, alive;
} Enemy;
#define MAX_ENEMIES 12
extern Enemy enemies[MAX_ENEMIES];
extern int enemy_count;

typedef struct {
  float mx, my;            /* left stick: strafe, forward */
  float rx, ry;            /* right stick: orbit camera, pitch */
  int attack, roll, lock, potion, run, start, back;
} Input;

void actors_draw(void);
void npcs_draw(void);
void npcs_lights(float cx, float cy);

void game_init(void);
void game_frame(float dt, const Input *in, int paused);
int game_started(void);

/* text helpers (font.c).  The glyph strip is packed into a power-of-two
 * texture because the GS only accepts POT dimensions. */
#define FONT_COLS 16
#define FONT_ROWS 6
#define FONT_CELL_W 6
#define FONT_CELL_H 8
#define FONT_TEX_W 128
#define FONT_TEX_H 64
void font_build(unsigned char *dst, int w, int h);
float text_width(const char *s, float scale);

/* ---- game states ----------------------------------------------------- */
typedef enum {
  GS_BOOT = 0,
  GS_TITLE,
  GS_MENU,
  GS_LOADING,
  GS_GAMEPLAY,
  GS_PAUSE,
  GS_INVENTORY,
  GS_SAVE_SELECT,
  GS_LOAD_SELECT,
  GS_DIALOGUE,
  GS_GAME_OVER,
  GS_ENDING
} GameState;

extern GameState game_state;
void game_set_state(GameState s);

/* combat and enemy AI exposed for host-side tests */
void combat_strike(Player *p, Enemy *enemies, int count);
void enemy_ai_update(Enemy *e, Player *p, float dt);
GameState game_get_state(void);
int game_get_save_slot(void);
const char *game_get_save_msg(void);

/* ---- inventory / equipment ------------------------------------------- */
#define INV_MAX 32
#define ITEM_NONE 0
enum {
  ITEM_POTION = 1,
  ITEM_STAMINA_DRAUGHT,
  ITEM_SWORD_IRON,
  ITEM_ARMOR_LEATHER,
  ITEM_GOLD_COIN,
  ITEM_KEY_FALLEN_GATE,
  ITEM_ITEM_COUNT
};
typedef struct { int id; int count; } InvSlot;
extern InvSlot inventory[INV_MAX];
extern int inv_count;
extern int player_gold;
int inv_add(int item_id, int count);
int inv_remove(int item_id, int count);
int inv_count_item(int item_id);
void inv_clear(void);

/* ---- quests ----------------------------------------------------------- */
typedef enum { Q_INACTIVE = 0, Q_ACTIVE, Q_COMPLETE, Q_FAILED } QuestState;
typedef struct {
  int id;
  QuestState state;
  int progress;
  int target;
  char title[48];
} Quest;
#define QUEST_COUNT 5
extern Quest quests[QUEST_COUNT];
void quest_init(void);
void quest_start(int id);
void quest_set_progress(int id, int progress);
void quest_complete(int id);
void quest_fail(int id);
int quest_is_active(int id);
int quest_is_complete(int id);

/* ---- save / load ------------------------------------------------------ */
#define SAVE_VERSION 3
#define NPC_LIFE_COUNT 7
#define WORLD_EVENT_CAP 8
#define SAVE_SLOT_COUNT 3
typedef struct {
  int version;
  float player_x, player_y, player_z, player_yaw;
  float player_hp, player_sta, player_potions;
  int gold;
  int inv[INV_MAX * 2];
  int quest_state[QUEST_COUNT];
  int quest_progress[QUEST_COUNT];
  int boss_defeated;
  int zone_id;
  int playtime_seconds;
  /* living world: NPC state */
  float npc_x[NPC_LIFE_COUNT];
  float npc_y[NPC_LIFE_COUNT];
  float npc_yaw[NPC_LIFE_COUNT];
  int npc_state[NPC_LIFE_COUNT];
  int npc_memory[NPC_LIFE_COUNT];
  int npc_relation[NPC_LIFE_COUNT];
  /* living world: event queue */
  int event_count;
  int event_type[WORLD_EVENT_CAP];
  int event_npc_a[WORLD_EVENT_CAP];
  int event_npc_b[WORLD_EVENT_CAP];
  float event_x[WORLD_EVENT_CAP];
  float event_y[WORLD_EVENT_CAP];
  float event_timer[WORLD_EVENT_CAP];
  int event_active[WORLD_EVENT_CAP];
  unsigned int checksum;
} SaveData;
int save_compute_checksum(const SaveData *s);
int save_validate(const SaveData *s);
int save_write(int slot);
int save_read(int slot, SaveData *out);
int save_exists(int slot);
void save_apply(const SaveData *s);
void save_capture(SaveData *s);

#endif

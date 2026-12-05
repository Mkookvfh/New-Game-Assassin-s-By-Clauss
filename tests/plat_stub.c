#include "game.h"

void plat_clear(int r, int g, int b) { (void)r; (void)g; (void)b; }
void plat_present(void) {}

void plat_tri(const float *sx, const float *sy, const float *u, const float *v,
              int n, int tex, int mat, int r, int g, int b, int a, int add,
              const unsigned char *cv)
{ (void)sx; (void)sy; (void)u; (void)v; (void)n; (void)tex; (void)mat; (void)r; (void)g; (void)b; (void)a; (void)add; (void)cv; }

void plat_rect(float x, float y, float w, float h, int r, int g, int b, int a)
{ (void)x; (void)y; (void)w; (void)h; (void)r; (void)g; (void)b; (void)a; }

void plat_text(float x, float y, float scale, const char *s, int r, int g, int b, int a)
{ (void)x; (void)y; (void)scale; (void)s; (void)r; (void)g; (void)b; (void)a; }

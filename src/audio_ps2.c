/* THE ASHEN KNIGHT — PS2 audio backend: audsrv + ADPCM. */
#include <stdio.h>
#include <audsrv.h>
#include "game.h"
#include "audio.h"
#include "sfx_data.h"

static audsrv_adpcm_t sfx[SFX_COUNT];
static int audio_ready = 0;

void audio_init(void)
{
  int i, r;

  r = audsrv_init();
  if (r != AUDSRV_ERR_NOERROR) {
    printf("ashen: audsrv_init failed (%d)\n", r);
    return;
  }
  audsrv_adpcm_init();
  audsrv_set_volume(100);

  for (i = 0; i < SFX_COUNT; i++) {
    r = audsrv_load_adpcm(&sfx[i], (void *)sfx_data[i], sfx_size[i]);
    if (r != AUDSRV_ERR_NOERROR)
      printf("ashen: load adpcm %d failed (%d)\n", i, r);
  }
  audio_ready = 1;
}

void audio_play(int id)
{
  if (!audio_ready || id < 0 || id >= SFX_COUNT) return;
  audsrv_play_adpcm(&sfx[id]);
}

void audio_shutdown(void)
{
  if (audio_ready) { audsrv_quit(); audio_ready = 0; }
}

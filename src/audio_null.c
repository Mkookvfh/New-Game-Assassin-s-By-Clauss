/* THE ASHEN KNIGHT — no-op audio backend for the host preview. */
#include "audio.h"

void audio_init(void) { }
void audio_play(int id) { (void)id; }
void audio_shutdown(void) { }

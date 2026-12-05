/* THE ASHEN KNIGHT — audio interface (platform independent). */
#ifndef AUDIO_H
#define AUDIO_H

enum {
  SFX_SWORD = 0,
  SFX_HIT,
  SFX_ENEMY_HURT,
  SFX_ENEMY_DEATH,
  SFX_ROLL,
  SFX_POTION,
  SFX_START,
  SFX_PAUSE,
  SFX_PAIN,
  SFX_PLAYER_DEATH,
  SFX_COUNT
};

void audio_init(void);
void audio_play(int id);
void audio_shutdown(void);

#endif /* AUDIO_H */

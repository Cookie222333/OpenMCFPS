// Per-weapon unique punchy SFX (35 firearm WAVs) + warm soft mechanical reload/empty/click cues.
#ifndef AUDIO_H
#define AUDIO_H

typedef enum {
    SFX_RELOAD = 0, SFX_EMPTY, SFX_BOLT, SFX_HIT, SFX_HEADSHOT, SFX_KILL, SFX_HURT,
    SFX_JUMP, SFX_PICKUP, SFX_BEEP, SFX_PLANT, SFX_DEFUSE, SFX_EXPLODE, SFX_MOLOTOV,
    SFX_CLICK, SFX_UI_SWITCH, SFX_UI_HOVER,
    SFX_COUNT,
    SFX_KNIFE = SFX_CLICK
} SfxId;

void audio_init(float volume);
void audio_set_volume(float volume);
void audio_play(SfxId id, float gain);
void audio_play_weapon(int weapon_id, float gain);
void audio_shutdown(void);

#endif

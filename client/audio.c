#include "audio.h"

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "raylib.h"
#include "weapons.h"

static const char *SFX_FILES[SFX_COUNT] = {
    "reload.wav", "empty.wav", "bolt.wav", "hit.wav", "headshot.wav", "kill.wav", "hurt.wav",
    "jump.wav", "pickup.wav", "beep.wav", "plant.wav", "defuse.wav", "explode.wav", "molotov.wav",
    "cozy_click.ogg", "cozy_switch.ogg", "cozy_click.ogg"
};

static Sound sounds[SFX_COUNT], weap_sounds[WEAP_COUNT];
static int   loaded[SFX_COUNT], w_loaded[WEAP_COUNT];
static int   audio_ok = 0;
static float master_vol = 0.7f;

static Sound synth_fallback(int is_gun)
{
    const int rate = 16000, frames = is_gun ? 2400 : 800;
    int16_t *pcm = (int16_t *)calloc((size_t)frames, sizeof(int16_t));
    for (int i = 0; i < frames; i++) {
        float u = (float)i / (float)frames;
        pcm[i] = (int16_t)(sinf(6.283f * (is_gun ? 180.0f : 420.0f) * (float)i / rate) * (1.0f - u) * 18000.0f);
    }
    Wave w = { (unsigned int)frames, (unsigned int)rate, 16, 1, pcm };
    Sound s = LoadSoundFromWave(w); free(pcm); return s;
}

static Sound load_rel(const char *file, int is_gun)
{
    const char *prefixes[] = { "assets/sfx/", "../assets/sfx/", "../../assets/sfx/" };
    char path[160];
    for (int p = 0; p < 3; p++) {
        snprintf(path, sizeof path, "%s%s", prefixes[p], file);
        if (FileExists(path)) { Sound s = LoadSound(path); if (s.frameCount > 0) return s; }
    }
    return synth_fallback(is_gun);
}

void audio_init(float volume)
{
    InitAudioDevice();
    if (!IsAudioDeviceReady()) return;
    audio_ok = 1;
    master_vol = volume < 0.0f ? 0.0f : (volume > 1.0f ? 1.0f : volume);
    SetMasterVolume(master_vol);
    for (int i = 0; i < SFX_COUNT; i++) { sounds[i] = load_rel(SFX_FILES[i], 0); loaded[i] = 1; }
    for (int w = 0; w < WEAP_C4; w++) {
        char fn[24]; snprintf(fn, sizeof fn, "w_%02d.wav", w);
        weap_sounds[w] = load_rel(fn, 1); w_loaded[w] = 1;
    }
}

void audio_set_volume(float volume)
{
    master_vol = volume < 0.0f ? 0.0f : (volume > 1.0f ? 1.0f : volume);
    if (audio_ok) SetMasterVolume(master_vol);
}

void audio_play(SfxId id, float gain)
{
    if (!audio_ok || master_vol <= 0.001f) return;
    if (id >= 0 && id < SFX_COUNT && loaded[id]) {
        SetSoundPitch(sounds[id], 1.0f); SetSoundVolume(sounds[id], gain * master_vol); PlaySound(sounds[id]);
    }
}

void audio_play_weapon(int wid, float gain)
{
    if (!audio_ok || master_vol <= 0.001f) return;
    if (wid >= 0 && wid < WEAP_C4 && w_loaded[wid]) {
        SetSoundPitch(weap_sounds[wid], 1.0f); SetSoundVolume(weap_sounds[wid], gain * master_vol); PlaySound(weap_sounds[wid]);
    }
}

void audio_shutdown(void)
{
    if (!audio_ok) return;
    for (int i = 0; i < SFX_COUNT; i++) if (loaded[i]) UnloadSound(sounds[i]);
    for (int w = 0; w < WEAP_C4; w++) if (w_loaded[w]) UnloadSound(weap_sounds[w]);
    CloseAudioDevice(); audio_ok = 0;
}

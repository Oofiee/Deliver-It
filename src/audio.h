#pragma once
#define NOMINMAX
#define MINIAUDIO_IMPLEMENTATION
#include "miniaudio.h"
#include <mutex>
#include <cmath>
#include <cstdlib>

enum Sfx { S_JUMP, S_GRAB, S_DROP, S_DELIVER, S_HIT, S_BURN, S_DIE, S_GATE,
           S_CHECK, S_WIN, S_LOSE, S_CLICK, SFX_COUNT };
struct Tone { float from, to, length, noise, volume; };   // pitch sweep in Hz, seconds
const Tone TONES[SFX_COUNT] = {
    {300,700,.15f,0,.25f}, {500,900,.08f,0,.25f}, {400,200,.12f,0,.25f}, {600,1500,.35f,0,.3f},
    {200,60,.25f,.6f,.4f}, {120,90,.18f,.9f,.2f}, {500,60,.7f,.1f,.35f}, {150,450,.3f,.2f,.2f},
    {700,1050,.3f,0,.25f}, {400,1200,.8f,0,.3f},  {300,80,1.0f,0,.35f},  {800,800,.05f,0,.2f}};

// All sound is synthesised here; miniaudio only sends the samples to the speakers
struct Audio {
    ma_device dev; std::mutex lock; bool ready = false, muted = false;
    float age[SFX_COUNT], phase[SFX_COUNT] = {};
    float musicTime = 0, mp = 0, bp = 0; int tune = 0;

    void init() {
        for (float& a : age) a = 99;
        ma_device_config c = ma_device_config_init(ma_device_type_playback);
        c.playback.format = ma_format_f32; c.playback.channels = 1; c.sampleRate = 44100;
        c.dataCallback = callback; c.pUserData = this;
        ready = ma_device_init(nullptr, &c, &dev) == MA_SUCCESS && ma_device_start(&dev) == MA_SUCCESS;
    }
    void shutdown() { if (ready) ma_device_uninit(&dev); }
    void play(Sfx s) {
        std::lock_guard<std::mutex> g(lock);
        if (s == S_BURN && age[s] < TONES[s].length) return;   // don't restart every frame
        age[s] = 0;
    }
    static void callback(ma_device* d, void* out, const void*, ma_uint32 frames) {
        Audio& a = *(Audio*)d->pUserData;
        std::lock_guard<std::mutex> g(a.lock);
        float* o = (float*)out;
        // background music: an 8-note loop per level (semitones above 220 Hz)
        static const int NOTES[3][8] = {{0,4,7,12,7,4,9,7}, {12,7,11,14,12,7,9,4}, {0,0,3,0,6,5,3,1}};
        static const float BEAT[3] = {.24f, .32f, .18f};
        for (ma_uint32 i = 0; i < frames; i++) {
            float dt = 1.0f / 44100, v = 0;
            float beat = BEAT[a.tune];
            a.musicTime = std::fmod(a.musicTime + dt, beat * 32);
            int step = int(a.musicTime / beat);
            float f = 220 * std::pow(2.0f, NOTES[a.tune][step % 8] / 12.0f);
            float fade = 1 - std::fmod(a.musicTime, beat) / beat;
            a.mp = std::fmod(a.mp + f*dt, 1.0f);
            a.bp = std::fmod(a.bp + 110 * std::pow(2.0f, NOTES[a.tune][(step/8)*2] / 12.0f) * dt, 1.0f);
            if (!a.muted) v = (std::fabs(a.mp*4 - 2) - 1) * .09f * fade + std::sin(a.bp * 6.2832f) * .07f;
            for (int s = 0; s < SFX_COUNT; s++) {
                const Tone& t = TONES[s];
                if (a.age[s] >= t.length) continue;
                float k = a.age[s] / t.length;
                a.phase[s] = std::fmod(a.phase[s] + (t.from + (t.to - t.from)*k) * dt, 1.0f);
                float wave = std::sin(a.phase[s] * 6.2832f);
                float noise = std::rand() / (float)RAND_MAX * 2 - 1;
                v += (wave*(1 - t.noise) + noise*t.noise) * t.volume * (1 - k);
                a.age[s] += dt;
            }
            o[i] = v;
        }
    }
};

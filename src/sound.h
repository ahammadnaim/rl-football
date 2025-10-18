
#pragma once

#include <raylib.h>
#include <vector>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <cstring>

// Configuration
static const int SAMPLE_RATE = 44100;
static const int CHANNELS = 1; // mono
static const int SAMPLE_SIZE_BITS = 16;

static SoundData bgSound = { 0 }; // placeholder for older raylib versions; we'll use Sound type below
static Sound bg = { 0 };
static Sound sndGoal = { 0 };
static Sound sndWin = { 0 };
static Sound sndBoundary = { 0 };
static bool bgLoopEnabled = true;

// Helpers
static inline short clamp16(int v) {
    if (v > 32767) return 32767;
    if (v < -32768) return -32768;
    return (short)v;
}

static Sound CreateSoundFromSamples(const std::vector<short>& samples) {
    // Allocate copy because LoadSoundFromWave expects the Wave.data pointer to be valid
    size_t sampleCount = samples.size();
    short* raw = (short*)malloc(sampleCount * sizeof(short));
    if (!raw) {
        return (Sound){ 0 };
    }
    memcpy(raw, samples.data(), sampleCount * sizeof(short));

    Wave wave = { 0 };
    wave.data = raw;
    wave.sampleCount = (unsigned int)sampleCount;
    wave.sampleRate = SAMPLE_RATE;
    wave.sampleSize = SAMPLE_SIZE_BITS;
    wave.channels = CHANNELS;

    Sound sound = LoadSoundFromWave(wave);

    // Free our raw buffer (raylib copies the data internally)
    free(raw);

    return sound;
}

static std::vector<short> GenSineSweep(float f0, float f1, float duration, float volume = 0.8f) {
    int totalSamples = (int)(duration * SAMPLE_RATE);
    std::vector<short> out;
    out.reserve(totalSamples);
    for (int i = 0; i < totalSamples; ++i) {
        float t = (float)i / SAMPLE_RATE;
        float frac = (float)i / (totalSamples > 1 ? (totalSamples - 1) : 1);
        float freq = f0 + (f1 - f0) * frac;
        float sample = sinf(2.0f * PI * freq * t);
        int val = (int)(sample * volume * 32767.0f);
        out.push_back(clamp16(val));
    }
    return out;
}

static std::vector<short> GenTone(float freq, float duration, float volume = 0.8f) {
    int totalSamples = (int)(duration * SAMPLE_RATE);
    std::vector<short> out;
    out.reserve(totalSamples);
    for (int i = 0; i < totalSamples; ++i) {
        float t = (float)i / SAMPLE_RATE;
        float sample = sinf(2.0f * PI * freq * t);
        int val = (int)(sample * volume * 32767.0f);
        out.push_back(clamp16(val));
    }
    return out;
}

static std::vector<short> GenWhiteNoise(float duration, float volume = 0.5f) {
    int totalSamples = (int)(duration * SAMPLE_RATE);
    std::vector<short> out;
    out.reserve(totalSamples);
    for (int i = 0; i < totalSamples; ++i) {
        float r = ((float)rand() / RAND_MAX) * 2.0f - 1.0f;
        int val = (int)(r * volume * 32767.0f);
        out.push_back(clamp16(val));
    }
    return out;
}

// Public API

// Initialize audio device and create sounds. Returns true on success.
static bool Init() {
    if (!IsAudioDeviceReady()) {
        InitAudioDevice();
        // If still not ready, fail
        if (!IsAudioDeviceReady()) return false;
    }
    srand((unsigned)time(NULL));

    // Background: moderate white noise of few seconds, will be looped
    {
        std::vector<short> bgSamples = GenWhiteNoise(3.0f, 0.18f); // 3 sec
        bg = CreateSoundFromSamples(bgSamples);
        SetSoundVolume(bg, 0.5f);
    }

    // Goal: short rising sweep + click
    {
        std::vector<short> sweep = GenSineSweep(400.0f, 1200.0f, 0.35f, 0.9f);
        std::vector<short> tail = GenWhiteNoise(0.05f, 0.5f);
        sweep.insert(sweep.end(), tail.begin(), tail.end());
        sndGoal = CreateSoundFromSamples(sweep);
        SetSoundVolume(sndGoal, 0.9f);
    }

    // Win: simple arpeggio of three tones
    {
        std::vector<short> song;
        std::vector<float> freqs = { 660.0f, 880.0f, 990.0f };
        for (size_t i = 0; i < freqs.size(); ++i) {
            std::vector<short> tone = GenTone(freqs[i], 0.22f, 0.9f);
            // apply small fade-out to avoid clicks
            int n = (int)tone.size();
            for (int j = 0; j < n; ++j) {
                float fade = 1.0f;
                if (j > n - 32) fade = 1.0f - (float)(j - (n - 32)) / 32.0f;
                tone[j] = (short)(tone[j] * fade);
            }
            song.insert(song.end(), tone.begin(), tone.end());
        }
        sndWin = CreateSoundFromSamples(song);
        SetSoundVolume(sndWin, 0.95f);
    }

    // Boundary: short click / thud
    {
        std::vector<short> click = GenWhiteNoise(0.06f, 1.0f);
        // apply envelope
        int n = (int)click.size();
        for (int i = 0; i < n; ++i) {
            float env = 1.0f;
            if (i > n/2) env = 1.0f - (float)(i - n/2) / (n/2);
            click[i] = (short)(click[i] * env * 0.9f);
        }
        sndBoundary = CreateSoundFromSamples(click);
        SetSoundVolume(sndBoundary, 0.9f);
    }

    return true;
}

// Call each frame to keep background looped. (Call before EndDrawing / per-frame update)
static void Update() {
    // If background enabled and not playing, replay
    if (bgLoopEnabled) {
        if (!IsSoundPlaying(bg)) {
            PlaySound(bg);
        }
    } else {
        if (IsSoundPlaying(bg)) StopSound(bg);
    }
}

// Enable/disable background noise
static void EnableBackground(bool enable) {
    bgLoopEnabled = enable;
    if (!enable && IsSoundPlaying(bg)) StopSound(bg);
    if (enable && !IsSoundPlaying(bg)) PlaySound(bg);
}

// Play effects
static void PlayGoal() {
    PlaySound(sndGoal);
}

static void PlayWin() {
    PlaySound(sndWin);
}

static void PlayBoundary() {
    PlaySound(sndBoundary);
}

// Set master volume (0.0..1.0)
static void SetVolume(float vol) {
    SetMasterVolume(vol);
}

// Unload all sounds and close audio device
static void Unload() {
    if (IsAudioDeviceReady()) {
        StopSound(bg);
        UnloadSound(bg);
        UnloadSound(sndGoal);
        UnloadSound(sndWin);
        UnloadSound(sndBoundary);
        CloseAudioDevice();
    }
}

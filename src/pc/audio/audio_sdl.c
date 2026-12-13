#include "pc/audio/audio_sdl.h"
#include <stdio.h>
#include <SDL3/SDL.h>

#include "SDL3/SDL_audio.h"
#include "SDL3/SDL_stdinc.h"
#include "audio_api.h"

static SDL_AudioDeviceID sDevice = 0;
static SDL_AudioStream *sStream = NULL;
static SDL_AudioSpec sSpec = { SDL_AUDIO_S16, 2, 32000 };

// nearest
static Uint16 *sAudioBuffer;
static int sFrequencyIn;

static bool audio_sdl_init(void) {
    if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) {
        fprintf(stderr, "SDL_InitSubSystem error: %s\n", SDL_GetError());
        return false;
    }

    SDL_AudioSpec spec; int frames;
    SDL_GetAudioDeviceFormat(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, &frames);
    sSpec.freq = spec.freq;
    sAudioBuffer = malloc(sizeof(Uint16) * (spec.freq / 60) * 4 * sSpec.channels);

    sDevice = SDL_OpenAudioDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &sSpec);
    if (sDevice == 0) {
        fprintf(stderr, "SDL_OpenAudioDevice error: %s\n", SDL_GetError());
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
        return false;
    }

    sStream = SDL_CreateAudioStream(&sSpec, &sSpec);
    if (sStream == NULL) {
        fprintf(stderr, "SDL_CreateAudioStream error: %s\n", SDL_GetError());
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
        return false;
    }

    if (!SDL_BindAudioStream(sDevice, sStream)) {
        fprintf(stderr, "SDL_BindAudioStream error: %s\n", SDL_GetError());
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
        return false;
    }
    
    SDL_ResumeAudioDevice(sDevice);
    return true;
}

static int audio_sdl_buffered(void) {
    return SDL_GetAudioStreamQueued(sStream) / 4;
}

static int audio_sdl_get_desired_buffered(void) {
    return 1100;
}

static void audio_sdl_set_frequency(int freq) {
    printf("The frequency is being set to %i", freq);
    sFrequencyIn = freq;
    // sSpec.freq = freq;
    // SDL_SetAudioStreamFormat(sStream, &sSpec, &sSpec);
}

static void audio_sdl_set_volume(float volume) {
    SDL_SetAudioStreamGain(sStream, volume);
}

static void audio_sdl_play(const uint8_t *buf, size_t len) {
    if (sSpec.freq != sFrequencyIn) {
        float scalar = (float)sSpec.freq / sFrequencyIn;
        len >>= 1;
        size_t newLen = len * scalar;
        for (size_t i=0; i<newLen; i++) {
            sAudioBuffer[i] = ((Sint16*)buf)[((int)(i/scalar) & ~1) | (i&1)];
        }
        SDL_PutAudioStreamData(sStream, sAudioBuffer, newLen<<1);
    } else {
        SDL_PutAudioStreamData(sStream, buf, len);
    }
}

static void audio_sdl_shutdown(void) {
    SDL_QuitSubSystem(SDL_INIT_AUDIO);
}

struct AudioAPI audio_sdl = {
    audio_sdl_init,
    audio_sdl_buffered,
    audio_sdl_get_desired_buffered,
    audio_sdl_set_frequency,
    audio_sdl_set_volume,
    audio_sdl_play,
    audio_sdl_shutdown
};

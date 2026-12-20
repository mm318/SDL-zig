/* Regression for optimized in-place S16 -> F32 conversion. No audio device is
   needed: verify every sample, including the first two in each callback block. */
#include "SDL.h"
#include <stdio.h>

static int check_samples(const float *actual, const Sint16 *input, int count,
                         const char *path)
{
    for (int i = 0; i < count; ++i) {
        const float expected = input[i] / 32768.0f;
        if (actual[i] != expected) {
            fprintf(stderr, "%s: block size %d, sample %d: got %g, expected %g\n",
                    path, count, i, actual[i], expected);
            return 1;
        }
    }
    return 0;
}

int main(void)
{
    const int sizes[] = { 1, 2, 3, 7, 8, 15, 16, 31, 256, 1024, 4096 };
    Sint16 input[4096];
    float output[4096];
    int failures = 0;

    for (int channels = 1; channels <= 2; ++channels) {
        SDL_AudioCVT cvt;
        SDL_AudioStream *stream = SDL_NewAudioStream(AUDIO_S16SYS, channels, 48000,
                                                    AUDIO_F32SYS, channels, 48000);
        if (!stream || SDL_BuildAudioCVT(&cvt, AUDIO_S16SYS, channels, 48000,
                                        AUDIO_F32SYS, channels, 48000) < 0) {
            fprintf(stderr, "Setup failed: %s\n", SDL_GetError());
            SDL_FreeAudioStream(stream);
            return 1;
        }
        for (size_t n = 0; n < SDL_arraysize(sizes); ++n) {
            const int count = sizes[n];
            if (count % channels) continue;
            /* Reuse the stream over multiple blocks, like the browser backend. */
            for (int block = 0; block < 4; ++block) {
                for (int i = 0; i < count; ++i) {
                    input[i] = (Sint16)((int)((i * 997u + block * 8191u) % 65536u) - 32768);
                }
                input[count - 1] = 32767;
                cvt.buf = (Uint8 *)output;
                cvt.len = count * sizeof(Sint16);
                SDL_memcpy(cvt.buf, input, cvt.len);
                if (SDL_ConvertAudio(&cvt) < 0 || cvt.len_cvt != count * sizeof(float)) {
                    fprintf(stderr, "Conversion failed: %s\n", SDL_GetError());
                    return 1;
                }
                failures += check_samples(output, input, count, "SDL_ConvertAudio");
                if (SDL_AudioStreamPut(stream, input, count * sizeof(Sint16)) < 0 ||
                    SDL_AudioStreamGet(stream, output, count * sizeof(float)) != count * sizeof(float)) {
                    fprintf(stderr, "Stream failed: %s\n", SDL_GetError());
                    return 1;
                }
                failures += check_samples(output, input, count, "SDL_AudioStream");
            }
        }
        SDL_FreeAudioStream(stream);
    }
    if (failures) return 1;
    puts("PCM conversion passed: every sample matches in mono/stereo callback blocks.");
    return 0;
}

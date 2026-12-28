#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

struct wav {
    FILE *file;
    uint32_t sample_rate;
    uint32_t samples;
};

int wav_open(struct wav *wav, const char *path, uint32_t sample_rate);

void wav_write(struct wav *wav, const float *samples, size_t count);

void wav_write_silence(struct wav *wav, uint64_t count);

/* Saves what was written so far, so that a crash does not lose it. */
int wav_save(struct wav *wav);

int wav_close(struct wav *wav);

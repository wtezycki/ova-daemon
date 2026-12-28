#include "wav.h"

struct wav_header {
    char riff[4];
    uint32_t riff_size;
    char wave[4];
    char fmt[4];
    uint32_t fmt_size;
    uint16_t format;
    uint16_t channels;
    uint32_t sample_rate;
    uint32_t bytes_per_second;
    uint16_t bytes_per_frame;
    uint16_t bits_per_sample;
    char data[4];
    uint32_t data_size;
};

static void write_header(struct wav *wav)
{
    uint32_t data_size = wav->samples * sizeof(int16_t);
    struct wav_header header = {
        .riff = { 'R', 'I', 'F', 'F' },
        .riff_size = sizeof(header) - 8 + data_size,
        .wave = { 'W', 'A', 'V', 'E' },
        .fmt = { 'f', 'm', 't', ' ' },
        .fmt_size = 16,
        .format = 1, /* PCM */
        .channels = 1,
        .sample_rate = wav->sample_rate,
        .bytes_per_second = wav->sample_rate * sizeof(int16_t),
        .bytes_per_frame = sizeof(int16_t),
        .bits_per_sample = 16,
        .data = { 'd', 'a', 't', 'a' },
        .data_size = data_size,
    };

    fwrite(&header, sizeof(header), 1, wav->file);
}

int wav_open(struct wav *wav, const char *path, uint32_t sample_rate)
{
    wav->file = fopen(path, "wbx"); /* x: never overwrite a file */
    if (wav->file == NULL)
        return -1;

    wav->sample_rate = sample_rate;
    wav->samples = 0;
    write_header(wav); /* sizes are filled in by wav_save() */
    return 0;
}

void wav_write(struct wav *wav, const float *samples, size_t count)
{
    for (size_t i = 0; i < count; i++) {
        float sample = samples[i];
        if (sample > 1.0f)
            sample = 1.0f;
        if (sample < -1.0f)
            sample = -1.0f;

        int16_t value = sample * 32767.0f;
        fwrite(&value, sizeof(value), 1, wav->file);
    }
    wav->samples += count;
}

void wav_write_silence(struct wav *wav, uint64_t count)
{
    const float silence = 0.0f;

    for (uint64_t i = 0; i < count; i++)
        wav_write(wav, &silence, 1);
}

int wav_save(struct wav *wav)
{
    if (fflush(wav->file) != 0 || ferror(wav->file))
        return -1;

    if (fseek(wav->file, 0, SEEK_SET) < 0)
        return -1;
    write_header(wav);
    if (fseek(wav->file, 0, SEEK_END) < 0 || ferror(wav->file))
        return -1;
    return 0;
}

int wav_close(struct wav *wav)
{
    int result = wav_save(wav);

    if (fclose(wav->file) != 0)
        result = -1;
    return result;
}

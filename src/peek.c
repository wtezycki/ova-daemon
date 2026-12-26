#include "log.h"
#include "shm.h"
#include "wav.h"

#include <errno.h>
#include <math.h>
#include <signal.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#define POLL_US       10000
#define SCREEN_NS     100000000ull
#define PLAIN_NS      1000000000ull
#define NO_DATA_NS    1000000000ull
#define LEVEL_FLOOR   -60
#define BAR_WIDTH     30

struct channel {
    const char *name;
    struct ova_ring_reader reader;
    float peak;
    uint64_t last_data_ns;
    struct wav wav;
    char wav_path[512];
};

static struct channel channels[] = {
    { .name = "mic" },
    { .name = "monitor" },
};
static const char *const ring_names[] = { OVA_SHM_MIC, OVA_SHM_MONITOR };

#define CHANNELS 2

static volatile sig_atomic_t interrupted;

static void on_signal(int signal_number)
{
    (void)signal_number;
    interrupted = 1;
}

static uint64_t now_ns(void)
{
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    return now.tv_sec * 1000000000ull + now.tv_nsec;
}

static int open_channel(struct channel *channel, const char *ring_name)
{
    size_t size;
    const struct ova_ring *ring = ova_shm_open(ring_name, &size);
    if (ring == NULL)
        return -1;

    if (ova_ring_reader_init(&channel->reader, ring, size) < 0) {
        log_err("%s is not a ring this program can read", ring_name);
        return -1;
    }

    channel->reader.pos = ring->write_pos;
    channel->last_data_ns = now_ns();
    return 0;
}

static int open_wav(struct channel *channel, const char *prefix)
{
    snprintf(channel->wav_path, sizeof(channel->wav_path), "%s-%s.wav",
             prefix, channel->name);

    if (wav_open(&channel->wav, channel->wav_path,
                 channel->reader.ring->sample_rate) < 0) {
        log_err("%s: %s", channel->wav_path, strerror(errno));
        return -1;
    }
    return 0;
}

static void read_channel(struct channel *channel)
{
    float samples[1600];

    for (;;) {
        uint64_t lost_before = channel->reader.lost;
        size_t count = ova_ring_read(&channel->reader, samples, 1600);

        # silence in place of lost samples keeps both files in step
        if (channel->wav.file != NULL) {
            wav_write_silence(&channel->wav, channel->reader.lost - lost_before);
            wav_write(&channel->wav, samples, count);
        }

        if (count == 0)
            return;

        channel->last_data_ns = now_ns();
        for (size_t i = 0; i < count; i++)
            channel->peak = fmaxf(channel->peak, fabsf(samples[i]));
    }
}

static void print_channel(struct channel *channel)
{
    char bar[BAR_WIDTH + 1];
    float level = LEVEL_FLOOR;

    if (channel->peak > 0)
        level = fmaxf(20 * log10f(channel->peak), LEVEL_FLOOR);
    channel->peak = 0;

    int filled = (level - LEVEL_FLOOR) * BAR_WIDTH / -LEVEL_FLOOR;
    for (int i = 0; i < BAR_WIDTH; i++)
        bar[i] = i < filled ? '#' : '.';
    bar[BAR_WIDTH] = '\0';

    printf("%-7s [%s] %4.0f dB  lost %llu", channel->name, bar, level,
           (unsigned long long)channel->reader.lost);
    if (now_ns() - channel->last_data_ns > NO_DATA_NS)
        printf("  no data");
}

static void print_channels(int terminal)
{
    static int drawn;

    if (terminal && drawn)
        printf("\033[%dA", CHANNELS);
    drawn = 1;

    for (int i = 0; i < CHANNELS; i++) {
        print_channel(&channels[i]);
        printf(terminal ? "\033[K\n" : "\n");
    }
    fflush(stdout);
}

static int daemon_stopped(void)
{
    for (int i = 0; i < CHANNELS; i++) {
        if (channels[i].reader.ring->state != OVA_RING_STOPPED)
            return 0;
    }
    return 1;
}

static void run(void)
{
    int terminal = isatty(STDOUT_FILENO);
    uint64_t interval = terminal ? SCREEN_NS : PLAIN_NS;
    uint64_t last_print = now_ns();
    int done = 0;

    while (!done) {
        int stopped = daemon_stopped();
        done = interrupted || stopped;

        for (int i = 0; i < CHANNELS; i++)
            read_channel(&channels[i]);

        if (done || now_ns() - last_print >= interval) {
            print_channels(terminal);
            last_print = now_ns();
        }

        if (stopped)
            log_info("the daemon has stopped");
        if (!done)
            usleep(POLL_US);
    }
}

static int close_wavs(void)
{
    int result = 0;

    for (int i = 0; i < CHANNELS; i++) {
        struct channel *channel = &channels[i];
        if (wav_close(&channel->wav) < 0) {
            log_err("%s: cannot save the whole recording", channel->wav_path);
            result = -1;
        } else {
            log_info("saved %s, %.1f s", channel->wav_path,
                     (double)channel->wav.samples / channel->wav.sample_rate);
        }
    }
    return result;
}

int main(int argc, char **argv)
{
    const char *wav_prefix = NULL;
    int option;

    ova_log_init("ova-peek", 0);

    while ((option = getopt(argc, argv, "w:")) != -1) {
        if (option != 'w')
            goto usage;
        wav_prefix = optarg;
    }
    if (optind != argc)
        goto usage;

    struct sigaction action = { .sa_handler = on_signal };
    sigaction(SIGINT, &action, NULL);
    sigaction(SIGTERM, &action, NULL);
    sigaction(SIGHUP, &action, NULL);

    for (int i = 0; i < CHANNELS; i++) {
        if (open_channel(&channels[i], ring_names[i]) < 0)
            return 1;
    }

    if (wav_prefix != NULL) {
        umask(077);
        for (int i = 0; i < CHANNELS; i++) {
            if (open_wav(&channels[i], wav_prefix) < 0)
                return 1;
        }
    }

    run();

    if (wav_prefix != NULL && close_wavs() < 0)
        return 1;
    return 0;

usage:
    fprintf(stderr, "usage: ova-peek [-w PREFIX]\n"
                    "  -w PREFIX  save to PREFIX-mic.wav and PREFIX-monitor.wav\n");
    return 2;
}

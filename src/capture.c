#include "capture.h"
#include "log.h"
#include "ring.h"
#include "rt.h"
#include "seccomp.h"

#include <spa/param/audio/format-utils.h>

static struct pw_main_loop *main_loop;
static struct pw_stream *mic_stream;
static struct pw_stream *monitor_stream;
static struct ova_ring *mic_ring;
static struct ova_ring *monitor_ring;
static int failed;

/* Each stream has its own data thread, created by PipeWire. 0.3.48 has no call
 * to reach it, so the thread raises its own priority on its first block. */
static void prepare_data_thread(void)
{
    static _Thread_local int ready;
    if (ready)
        return;

    ready = 1;
    rt_raise_priority();
}

static void copy_samples(struct pw_stream *stream, struct ova_ring *ring)
{
    prepare_data_thread();

    struct pw_buffer *buffer = pw_stream_dequeue_buffer(stream);
    if (buffer == NULL)
        return;

    float *samples = buffer->buffer->datas[0].data;
    size_t bytes = buffer->buffer->datas[0].chunk->size;
    if (samples != NULL)
        ova_ring_write(ring, samples, bytes / sizeof(float));

    pw_stream_queue_buffer(stream, buffer);
}

static void on_mic_samples(void *data)
{
    (void)data;
    copy_samples(mic_stream, mic_ring);
}

static void on_monitor_samples(void *data)
{
    (void)data;
    copy_samples(monitor_stream, monitor_ring);
}

static void on_state_changed(void *data, enum pw_stream_state old_state,
                             enum pw_stream_state new_state, const char *error)
{
    (void)data;
    (void)old_state;

    if (new_state == PW_STREAM_STATE_ERROR) {
        log_err("PipeWire: %s", error);
        failed = 1;
        pw_main_loop_quit(main_loop);
    }
}

static const struct pw_stream_events mic_events = {
    PW_VERSION_STREAM_EVENTS,
    .process = on_mic_samples,
    .state_changed = on_state_changed,
};

static const struct pw_stream_events monitor_events = {
    PW_VERSION_STREAM_EVENTS,
    .process = on_monitor_samples,
    .state_changed = on_state_changed,
};

static struct pw_stream *create_stream(const char *name, const char *from_output,
                                       const struct pw_stream_events *events)
{
    struct pw_properties *properties = pw_properties_new(
        PW_KEY_MEDIA_TYPE, "Audio",
        PW_KEY_MEDIA_CATEGORY, "Capture",
        PW_KEY_MEDIA_ROLE, "Communication",
        PW_KEY_STREAM_CAPTURE_SINK, from_output,
        NULL);

    return pw_stream_new_simple(pw_main_loop_get_loop(main_loop), name,
                                properties, events, NULL);
}

static int connect_stream(struct pw_stream *stream)
{
    struct spa_audio_info_raw format = {
        .format = SPA_AUDIO_FORMAT_F32,
        .rate = OVA_SAMPLE_RATE,
        .channels = 1,
    };

    uint8_t memory[1024];
    struct spa_pod_builder builder = SPA_POD_BUILDER_INIT(memory, sizeof(memory));
    const struct spa_pod *params[1];
    params[0] = spa_format_audio_raw_build(&builder, SPA_PARAM_EnumFormat, &format);

    int flags = PW_STREAM_FLAG_AUTOCONNECT | PW_STREAM_FLAG_MAP_BUFFERS |
                PW_STREAM_FLAG_RT_PROCESS;

    return pw_stream_connect(stream, PW_DIRECTION_INPUT, PW_ID_ANY, flags, params, 1);
}

int capture_run(struct pw_main_loop *loop, struct ova_ring *mic,
                struct ova_ring *monitor)
{
    main_loop = loop;
    mic_ring = mic;
    monitor_ring = monitor;

    mic_stream = create_stream("ova-mic", "false", &mic_events);
    monitor_stream = create_stream("ova-monitor", "true", &monitor_events);
    if (mic_stream == NULL || monitor_stream == NULL) {
        log_err("cannot create PipeWire streams");
        return -1;
    }

    if (connect_stream(mic_stream) < 0 || connect_stream(monitor_stream) < 0) {
        log_err("cannot connect to PipeWire");
        return -1;
    }

    /* Recording without the promised protection is worse than not recording. */
    if (seccomp_block_network() < 0)
        return -1;

    /* Only now: the data threads and their stacks already exist. */
    rt_lock_memory();

    log_info("recording");
    pw_main_loop_run(main_loop);

    pw_stream_destroy(mic_stream);
    pw_stream_destroy(monitor_stream);

    if (failed)
        return -1;
    return 0;
}

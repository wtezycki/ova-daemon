/* ova-daemon: capture microphone and output monitor into shared memory. */
#include "capture.h"
#include "log.h"
#include "shm.h"

#include <signal.h>
#include <string.h>

static struct pw_main_loop *loop;

static void on_signal(void *data, int signal_number)
{
    (void)data;
    log_info("received %s, shutting down", strsignal(signal_number));
    pw_main_loop_quit(loop);
}

int main(void)
{
    ova_log_init("ova-daemon", 0);
    pw_init(NULL, NULL);

    loop = pw_main_loop_new(NULL);
    if (loop == NULL) {
        log_err("cannot create the PipeWire loop");
        return 1;
    }

    struct pw_loop *signals = pw_main_loop_get_loop(loop);
    pw_loop_add_signal(signals, SIGINT, on_signal, NULL);
    pw_loop_add_signal(signals, SIGTERM, on_signal, NULL);
    pw_loop_add_signal(signals, SIGHUP, on_signal, NULL);
    pw_loop_add_signal(signals, SIGQUIT, on_signal, NULL);

    struct ova_ring *mic = ova_shm_create(OVA_SHM_MIC);
    struct ova_ring *monitor = ova_shm_create(OVA_SHM_MONITOR);
    if (mic == NULL || monitor == NULL)
        return 1;

    int result = capture_run(loop, mic, monitor);

    ova_shm_remove(OVA_SHM_MIC, mic);
    ova_shm_remove(OVA_SHM_MONITOR, monitor);

    if (result < 0)
        return 1;
    return 0;
}

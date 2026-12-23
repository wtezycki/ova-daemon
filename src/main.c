/* ova-daemon: capture microphone and output monitor into shared memory. */
#include "log.h"
#include "shm.h"

#include <errno.h>
#include <signal.h>
#include <string.h>

static void block_exit_signals(sigset_t *sigs)
{
    sigemptyset(sigs);
    sigaddset(sigs, SIGINT);   /* Ctrl+C */
    sigaddset(sigs, SIGTERM);  /* kill, systemctl stop */
    sigaddset(sigs, SIGHUP);   /* terminal closed */
    sigaddset(sigs, SIGQUIT);  /* Ctrl+\ */
    sigprocmask(SIG_BLOCK, sigs, NULL);
}

static int wait_for_exit_signal(const sigset_t *sigs)
{
    siginfo_t si;

    while (sigwaitinfo(sigs, &si) < 0) {
        if (errno != EINTR) {
            log_err("sigwaitinfo: %s", strerror(errno));
            return -1;
        }
    }
    log_info("received %s, shutting down", strsignal(si.si_signo));
    return 0;
}

int main(void)
{
    sigset_t sigs;

    ova_log_init(0);
    block_exit_signals(&sigs);

    struct ova_ring *mic = ova_shm_create(OVA_SHM_MIC);
    struct ova_ring *monitor = ova_shm_create(OVA_SHM_MONITOR);
    if (mic == NULL || monitor == NULL)
        return 1;

    log_info("running");
    int result = wait_for_exit_signal(&sigs);

    ova_shm_remove(OVA_SHM_MIC, mic);
    ova_shm_remove(OVA_SHM_MONITOR, monitor);

    if (result < 0)
        return 1;
    return 0;
}

/* ova-daemon: capture microphone and output monitor into shared memory. */
#include "log.h"

#include <errno.h>
#include <signal.h>
#include <string.h>

/* Signals that end the daemon. They are blocked and received with
 * sigwaitinfo(), so shutdown runs as normal code, not in a handler. */
static void block_exit_signals(sigset_t *sigs)
{
    sigemptyset(sigs);
    sigaddset(sigs, SIGINT);   /* Ctrl+C */
    sigaddset(sigs, SIGTERM);  /* kill, systemctl stop */
    sigaddset(sigs, SIGHUP);   /* terminal closed */
    sigaddset(sigs, SIGQUIT);  /* Ctrl+\ */
    /* Blocked before any thread starts, so every thread inherits it. */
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

    log_info("running");
    if (wait_for_exit_signal(&sigs) < 0)
        return 1;
    return 0;
}

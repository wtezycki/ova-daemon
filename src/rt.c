#include "rt.h"
#include "log.h"

#include <errno.h>
#include <pthread.h>
#include <sched.h>
#include <string.h>
#include <sys/mman.h>

/* Below the PipeWire server (88), so that we never hold it back. */
#define RT_PRIORITY 80

void rt_lock_memory(void)
{
    if (mlockall(MCL_CURRENT | MCL_FUTURE) < 0) {
        log_warn("memory not locked: %s (see docs/setup.md)", strerror(errno));
        return;
    }
    log_info("memory locked");
}

void rt_raise_priority(void)
{
    struct sched_param param = { .sched_priority = RT_PRIORITY };

    int error = pthread_setschedparam(pthread_self(), SCHED_FIFO, &param);
    if (error != 0) {
        log_warn("no real-time priority: %s (see docs/setup.md)", strerror(error));
        return;
    }
    log_info("data thread runs with SCHED_FIFO priority %d", RT_PRIORITY);
}

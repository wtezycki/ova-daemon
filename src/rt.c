#include "rt.h"
#include "log.h"

#include <errno.h>
#include <pthread.h>
#include <sched.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/resource.h>

#define RT_PRIORITY 80 /* below the PipeWire server (88) */

void rt_lock_memory(void)
{
    int flags = MCL_CURRENT;
    struct rlimit limit;

    if (getrlimit(RLIMIT_MEMLOCK, &limit) == 0 && limit.rlim_cur == RLIM_INFINITY)
        flags |= MCL_FUTURE;

    if (mlockall(flags) < 0) {
        log_warn("memory not locked: %s (see docs/setup.md)", strerror(errno));
        return;
    }
    log_info("memory locked");
}

void rt_raise_priority(void)
{
    struct sched_param param = { .sched_priority = RT_PRIORITY };

    int error = pthread_setschedparam(pthread_self(),
                                      SCHED_FIFO | SCHED_RESET_ON_FORK, &param);
    if (error != 0) {
        log_warn("no real-time priority: %s (see docs/setup.md)", strerror(error));
        return;
    }
    log_info("data thread runs with SCHED_FIFO priority %d", RT_PRIORITY);
}

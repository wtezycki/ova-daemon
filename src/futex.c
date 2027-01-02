#include "futex.h"

#include <limits.h>
#include <linux/futex.h>
#include <sys/syscall.h>
#include <time.h>
#include <unistd.h>

#define EVERYONE   INT_MAX
#define TIMEOUT_NS 100000000

void ova_futex_wake(_Atomic uint32_t *counter)
{
    *counter += 1;
    syscall(SYS_futex, counter, FUTEX_WAKE, EVERYONE, NULL, NULL, 0);
}

void ova_futex_wait(const _Atomic uint32_t *counter, uint32_t old_value)
{
    struct timespec timeout = { .tv_nsec = TIMEOUT_NS };

    syscall(SYS_futex, counter, FUTEX_WAIT, old_value, &timeout, NULL, 0);
}

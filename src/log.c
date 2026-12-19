#include "log.h"

#include <stdarg.h>
#include <stdio.h>

static int debug_enabled;

void ova_log_init(int verbose)
{
    debug_enabled = verbose;
}

/* level == NULL means a debug message, printed only with --verbose. */
void ova_log(const char *level, const char *fmt, ...)
{
    char line[512];
    va_list ap;

    if (!level && !debug_enabled)
        return;

    va_start(ap, fmt);
    vsnprintf(line, sizeof(line), fmt, ap);
    va_end(ap);

    /* One fprintf per line, so lines from different threads do not mix. */
    fprintf(stderr, "ova-daemon: %s: %s\n", level ? level : "debug", line);
}

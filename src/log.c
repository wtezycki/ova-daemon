#include "log.h"

#include <stdarg.h>
#include <stdio.h>

static const char *program_name = "ova";
static int debug_enabled;

void ova_log_init(const char *program, int verbose)
{
    program_name = program;
    debug_enabled = verbose;
}

void ova_log(const char *level, const char *fmt, ...)
{
    char line[512];
    va_list ap;

    if (!level && !debug_enabled)
        return;

    va_start(ap, fmt);
    vsnprintf(line, sizeof(line), fmt, ap);
    va_end(ap);

    fprintf(stderr, "%s: %s: %s\n", program_name, level ? level : "debug", line);
}

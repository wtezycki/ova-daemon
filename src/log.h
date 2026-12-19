/* Logging to stderr. Under systemd stderr goes to the journal.
 * Not real-time safe: never call it from the audio callback. */
#ifndef OVA_LOG_H
#define OVA_LOG_H

void ova_log_init(int verbose);
void ova_log(const char *level, const char *fmt, ...)
    __attribute__((format(printf, 2, 3)));

#define log_err(...)   ova_log("error", __VA_ARGS__)
#define log_warn(...)  ova_log("warning", __VA_ARGS__)
#define log_info(...)  ova_log("info", __VA_ARGS__)
#define log_debug(...) ova_log(NULL, __VA_ARGS__)

#endif

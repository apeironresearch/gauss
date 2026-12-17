#include "core/log.h"

#include <stdarg.h>
#include <stdio.h>

/*
 * The active minimum log level. Lines strictly below this are dropped. File-local
 * mutable global, hence the g_gauss_ prefix required by the coding style.
 */
static gauss_log_level_t g_gauss_log_level = GAUSS_LOG_INFO;

void gauss_log_set_level(gauss_log_level_t level) {
    g_gauss_log_level = level;

    return;
}

void gauss_log_emit(gauss_log_level_t level, const char *func, const char *fmt, ...) {
    char message[GAUSS_LOG_MSG_MAX];
    va_list args;
    int written = 0;

    if(level < g_gauss_log_level) {
        return;
    }

    if(!func) {
        func = "unknown";
    }

    if(!fmt) {
        fmt = "(no message)";
    }

    va_start(args, fmt);
    written = vsnprintf(message, sizeof(message), fmt, args);
    va_end(args);

    if(written < 0) {
        fprintf(stderr, "[GAUSS] %s: <log formatting error>\n", func);
        return;
    }

    fprintf(stderr, "[GAUSS] %s: %s\n", func, message);

    return;
}

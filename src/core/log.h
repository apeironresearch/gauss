#ifndef GAUSS_CORE_LOG_H
#define GAUSS_CORE_LOG_H

/*
 * gauss logging.
 *
 * Every log line has the fixed structure required by the coding style:
 *
 *     [GAUSS] function_name: log content
 *
 * The function_name is captured automatically from __func__ by the macros below, so
 * call sites only provide the message (and printf-style arguments):
 *
 *     gauss_log_error("allocation of %zu bytes failed", cap);
 *
 * Output goes to stderr. A minimum level can be set to suppress lower-severity lines;
 * the default is GAUSS_LOG_INFO.
 */

typedef enum {
    GAUSS_LOG_DEBUG = 0,
    GAUSS_LOG_INFO,
    GAUSS_LOG_WARN,
    GAUSS_LOG_ERROR
} gauss_log_level_t;

/* Longest formatted message body, in bytes, including the terminating NUL. */
#define GAUSS_LOG_MSG_MAX 1024

/*
 * Set the minimum level that will be emitted. Lines below it are dropped silently.
 */
void gauss_log_set_level(gauss_log_level_t level);

/*
 * Emit one log line. Prefer the gauss_log_* macros below over calling this directly,
 * so that __func__ is filled in for you. `fmt` is a printf-style format string.
 */
void gauss_log_emit(gauss_log_level_t level, const char *func, const char *fmt, ...);

/*
 * The format string is passed as the first variadic argument (not a named parameter),
 * so __VA_ARGS__ always expands to at least one token. This keeps the macros strict
 * ISO C (no GNU `##__VA_ARGS__` extension) and clean under -Wpedantic.
 */
#define gauss_log_debug(...) gauss_log_emit(GAUSS_LOG_DEBUG, __func__, __VA_ARGS__)
#define gauss_log_info(...)  gauss_log_emit(GAUSS_LOG_INFO,  __func__, __VA_ARGS__)
#define gauss_log_warn(...)  gauss_log_emit(GAUSS_LOG_WARN,  __func__, __VA_ARGS__)
#define gauss_log_error(...) gauss_log_emit(GAUSS_LOG_ERROR, __func__, __VA_ARGS__)

#endif /* GAUSS_CORE_LOG_H */

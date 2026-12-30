#ifndef LOG_H
#define LOG_H

#include <stdio.h>

enum log_level { LOG_ERROR, LOG_WARN, LOG_INFO, LOG_DEBUG, LOG_LEVELS };

/* Messages with a larger number than this are not even built into the
   program. This is independent of the level while running. */
#ifndef LOG_BUILD_LEVEL
#define LOG_BUILD_LEVEL LOG_DEBUG
#endif

/* At the start, nobody listens: without an output, nothing is written.
   The level at the start is LOG_INFO. */
void log_set_level(enum log_level level);
void log_set_output(FILE *out);

/* Do not call this one yourself, but the macros below. */
__attribute__((format(printf, 4, 5)))
void log_write(enum log_level level, const char *file, int line,
               const char *format, ...);

#define LOG_AT(level, ...) \
    do { \
        if ((level) <= LOG_BUILD_LEVEL) { \
            log_write((level), __FILE__, __LINE__, __VA_ARGS__); \
        } \
    } while (0)

#define log_error(...) LOG_AT(LOG_ERROR, __VA_ARGS__)
#define log_warn(...)  LOG_AT(LOG_WARN, __VA_ARGS__)
#define log_info(...)  LOG_AT(LOG_INFO, __VA_ARGS__)
#define log_debug(...) LOG_AT(LOG_DEBUG, __VA_ARGS__)

#endif

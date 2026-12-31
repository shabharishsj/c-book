#ifndef STATUS_H
#define STATUS_H

/* The compiler warns if the result of such a function is ignored. */
#define MUST_USE __attribute__((warn_unused_result))

enum status {
    STATUS_OK = 0,
    STATUS_NO_MEMORY,
    STATUS_NO_FILE,
    STATUS_BAD_FORMAT,      /* the text cannot be understood */
    STATUS_BAD_VALUE,       /* understood, but not allowed */
    STATUS_HARDWARE
};

/* A short text for people. Never NULL. */
const char *status_text(enum status status);

#endif

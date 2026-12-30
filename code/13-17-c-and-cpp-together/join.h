#ifndef JOIN_H
#define JOIN_H

#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* false if it does not fit, or if there is no memory */
bool join(char *to, size_t size, const char *a, const char *b);

#ifdef __cplusplus
}
#endif

#endif

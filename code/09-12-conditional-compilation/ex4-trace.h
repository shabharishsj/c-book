#ifndef TRACE_H
#define TRACE_H

#include <stdio.h>

/* 0 nothing, 1 errors, 2 also info, 3 everything */
#ifndef TRACE_LEVEL
#define TRACE_LEVEL 2
#endif

#if TRACE_LEVEL < 0 || TRACE_LEVEL > 3
#error "TRACE_LEVEL must be from 0 to 3"
#endif

#define TRACE_PRINT(letter, ...)   \
    do {                           \
        printf("[" letter "] ");   \
        printf(__VA_ARGS__);       \
        printf("\n");              \
    } while (0)

#if TRACE_LEVEL >= 1
#define TRACE_ERROR(...) TRACE_PRINT("E", __VA_ARGS__)
#else
#define TRACE_ERROR(...) ((void)0)
#endif

#if TRACE_LEVEL >= 2
#define TRACE_INFO(...) TRACE_PRINT("I", __VA_ARGS__)
#else
#define TRACE_INFO(...) ((void)0)
#endif

#if TRACE_LEVEL >= 3
#define TRACE_DEBUG(...) TRACE_PRINT("D", __VA_ARGS__)
#else
#define TRACE_DEBUG(...) ((void)0)
#endif

#endif /* TRACE_H */

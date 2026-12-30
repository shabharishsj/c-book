#ifndef TSAN_THREADS_H
#define TSAN_THREADS_H

/* Replaces <threads.h> for tests with ThreadSanitizer, which knows only
   the functions of POSIX. Contains only what our programs need. */
#include <pthread.h>
#include <sched.h>
#include <stdint.h>
#include <stdlib.h>
#include <time.h>

enum { thrd_success, thrd_error, thrd_nomem };
enum { mtx_plain };

typedef pthread_t thrd_t;
typedef pthread_mutex_t mtx_t;
typedef pthread_cond_t cnd_t;

/* C23 declares these two in <stdlib.h> as well: take other names. */
#define once_flag tsan_once_flag
#define call_once tsan_call_once
#undef ONCE_FLAG_INIT
#define ONCE_FLAG_INIT PTHREAD_ONCE_INIT
typedef pthread_once_t once_flag;
typedef int (*thrd_start_t)(void *);

struct tsan_start {
    thrd_start_t function;
    void *argument;
};

static void *tsan_run(void *p)
{
    struct tsan_start s = *(struct tsan_start *)p;

    free(p);
    return (void *)(intptr_t)s.function(s.argument);
}

static inline int thrd_create(thrd_t *t, thrd_start_t function, void *argument)
{
    struct tsan_start *s = malloc(sizeof *s);

    if (s == NULL) {
        return thrd_nomem;
    }
    *s = (struct tsan_start){function, argument};
    if (pthread_create(t, NULL, tsan_run, s) != 0) {
        free(s);
        return thrd_error;
    }
    return thrd_success;
}

static inline int thrd_join(thrd_t t, int *result)
{
    void *value = NULL;

    if (pthread_join(t, &value) != 0) {
        return thrd_error;
    }
    if (result != NULL) {
        *result = (int)(intptr_t)value;
    }
    return thrd_success;
}

static inline int mtx_init(mtx_t *m, int type)
{
    (void)type;
    return pthread_mutex_init(m, NULL) == 0 ? thrd_success : thrd_error;
}

static inline int mtx_lock(mtx_t *m) { return pthread_mutex_lock(m) == 0 ? thrd_success : thrd_error; }
static inline int mtx_unlock(mtx_t *m) { return pthread_mutex_unlock(m) == 0 ? thrd_success : thrd_error; }
static inline void mtx_destroy(mtx_t *m) { pthread_mutex_destroy(m); }
static inline int cnd_init(cnd_t *c) { return pthread_cond_init(c, NULL) == 0 ? thrd_success : thrd_error; }
static inline int cnd_wait(cnd_t *c, mtx_t *m) { return pthread_cond_wait(c, m) == 0 ? thrd_success : thrd_error; }
static inline int cnd_signal(cnd_t *c) { return pthread_cond_signal(c) == 0 ? thrd_success : thrd_error; }
static inline int cnd_broadcast(cnd_t *c) { return pthread_cond_broadcast(c) == 0 ? thrd_success : thrd_error; }
static inline void cnd_destroy(cnd_t *c) { pthread_cond_destroy(c); }
static inline void call_once(once_flag *f, void (*function)(void)) { pthread_once(f, function); }
int nanosleep(const struct timespec *t, struct timespec *rest);    /* POSIX */
static inline void thrd_yield(void) { sched_yield(); }
static inline int thrd_sleep(const struct timespec *t, struct timespec *rest) { return nanosleep(t, rest); }

#endif

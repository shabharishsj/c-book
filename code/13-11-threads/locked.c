#include <stdio.h>
#include <threads.h>

enum { EACH = 100000 };

static mtx_t lock;              /* protects visitors */
static int visitors = 0;

static int count(void *argument)
{
    (void)argument;
    for (int i = 0; i < EACH; i++) {
        mtx_lock(&lock);
        visitors++;
        mtx_unlock(&lock);
    }
    return 0;
}

int main(void)
{
    thrd_t a;
    thrd_t b;

    if (mtx_init(&lock, mtx_plain) != thrd_success
        || thrd_create(&a, count, NULL) != thrd_success
        || thrd_create(&b, count, NULL) != thrd_success) {
        fprintf(stderr, "cannot begin\n");
        return 1;
    }
    thrd_join(a, NULL);
    thrd_join(b, NULL);
    mtx_destroy(&lock);
    printf("%d\n", visitors);
    return 0;
}

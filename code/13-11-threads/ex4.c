#include <stdbool.h>
#include <stdio.h>
#include <threads.h>

enum { MAX_THREADS = 16, BLOCK = 100, MAX_N = 1000000 };

static mtx_t lock;
static int next = 0;            /* only while holding lock */
static int last = 0;            /* not changed any more after the start */

/* The first number of a block that nobody else gets. */
static int next_block(void)
{
    mtx_lock(&lock);

    int first = next;

    if (next <= last) {
        next += BLOCK;
    }
    mtx_unlock(&lock);
    return first;
}

static bool is_prime(int n)
{
    if (n < 2) {
        return false;
    }
    for (int d = 2; d * d <= n; d++) {
        if (n % d == 0) {
            return false;
        }
    }
    return true;
}

/* Returns how many primes this thread has found. */
static int worker(void *argument)
{
    int found = 0;

    (void)argument;
    for (int first = next_block(); first <= last; first = next_block()) {
        for (int n = first; n < first + BLOCK && n <= last; n++) {
            if (is_prime(n)) {
                found++;
            }
        }
    }
    return found;
}

int main(void)
{
    thrd_t threads[MAX_THREADS];
    int count = 0;
    int total = 0;

    if (scanf("%d %d", &last, &count) != 2 || last < 2 || last > MAX_N
        || count < 1 || count > MAX_THREADS) {
        fprintf(stderr, "usage: N (2 to 1000000) and T (1 to 16)\n");
        return 1;
    }
    if (mtx_init(&lock, mtx_plain) != thrd_success) {
        return 1;
    }
    for (int i = 0; i < count; i++) {
        if (thrd_create(&threads[i], worker, NULL) != thrd_success) {
            fprintf(stderr, "cannot start a thread\n");
            return 1;
        }
    }
    for (int i = 0; i < count; i++) {
        int found = 0;

        thrd_join(threads[i], &found);
        total += found;
    }
    mtx_destroy(&lock);
    printf("%d\n", total);
    return 0;
}

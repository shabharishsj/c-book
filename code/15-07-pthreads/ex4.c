#include <pthread.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MOST_THREADS = 16, LARGEST = 10000000 };

struct task {
    long first;
    long step;
    long last;
    long count;                 /* out */
};

static bool is_prime(long n)
{
    if (n % 2 == 0) {
        return n == 2;
    }
    for (long d = 3; d * d <= n; d += 2) {
        if (n % d == 0) {
            return false;
        }
    }
    return true;
}

static void *count_primes(void *argument)
{
    struct task *t = argument;
    long count = 0;             /* local: no thread disturbs another one */

    for (long n = t->first; n <= t->last; n += t->step) {
        if (is_prime(n)) {
            count++;
        }
    }
    t->count = count;
    return NULL;
}

/* The number in text, or 0 if it is not from 1 to largest. */
static long parse(const char *text, long largest)
{
    char *end = NULL;
    long n = strtol(text, &end, 10);

    return end != text && *end == '\0' && n >= 1 && n <= largest ? n : 0;
}

int main(int argc, char *argv[])
{
    long threads = argc == 3 ? parse(argv[1], MOST_THREADS) : 0;
    long last = argc == 3 ? parse(argv[2], LARGEST) : 0;
    pthread_t helpers[MOST_THREADS];
    struct task tasks[MOST_THREADS];
    long total = 0;

    if (threads == 0 || last < 2) {
        fprintf(stderr, "Usage: ex4 T N\n");
        return 2;
    }
    for (long i = 0; i < threads; i++) {
        tasks[i] = (struct task){.first = i + 2, .step = threads, .last = last};

        int error = pthread_create(&helpers[i], NULL, count_primes, &tasks[i]);

        if (error != 0) {
            fprintf(stderr, "ex4: %s\n", strerror(error));
            return 1;
        }
    }
    for (long i = 0; i < threads; i++) {
        pthread_join(helpers[i], NULL);
        total += tasks[i].count;
    }
    printf("%ld: %ld primes\n", last, total);
    return 0;
}

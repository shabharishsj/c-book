#include <stdbool.h>
#include <stdio.h>

static long steps;

static bool slow_is_prime(int n)
{
    if (n < 2) {
        return false;
    }
    for (int d = 2; d < n; d++) {
        steps++;
        if (n % d == 0) {
            return false;
        }
    }
    return true;
}

/* Even numbers at once, then only odd divisors up to the root. */
static bool fast_is_prime(int n)
{
    if (n < 2) {
        return false;
    }
    if (n % 2 == 0) {
        return n == 2;
    }
    for (int d = 3; d * d <= n; d += 2) {
        steps++;
        if (n % d == 0) {
            return false;
        }
    }
    return true;
}

static void count(const char *name, bool (*is_prime)(int))
{
    int primes = 0;

    steps = 0;
    for (int n = 0; n < 10000; n++) {
        if (is_prime(n)) {
            primes++;
        }
    }
    printf("%s: %d primes, %ld steps\n", name, primes, steps);
}

int main(void)
{
    count("slow", slow_is_prime);
    count("fast", fast_is_prime);
    return 0;
}

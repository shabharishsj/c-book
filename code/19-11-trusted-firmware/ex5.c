#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

/* The smallest divisor from 2 on. For a prime number, this is n itself. */
static long long smallest_divisor(long long n)
{
    for (long long i = 2; i * i <= n; i++) {
        if (n % i == 0) {
            return i;
        }
    }
    return n;
}

static bool parse(const char *text, long long least, long long most, long long *value)
{
    char *end = NULL;

    *value = strtoll(text, &end, 10);
    return isdigit((unsigned char)text[0]) && *end == '\0' && *value >= least && *value <= most;
}

int main(int argc, char *argv[])
{
    long long n = 0;
    long long key = 0;

    if (argc != 3 || !parse(argv[1], 6, 1000000000000, &n) || !parse(argv[2], 2, 1000000, &key)) {
        fprintf(stderr, "Usage: ex5 N KEY\n");
        return 2;
    }

    long long p = smallest_divisor(n);
    long long q = n / p;
    long long phi = (p - 1) * (q - 1);

    if (p == n || p == q || smallest_divisor(q) != q || key >= phi) {
        printf("not a key\n");
        return 1;
    }
    for (long long i = 0; i < key; i++) {
        if ((1 + i * phi) % key == 0) {
            printf("%lld = %lld x %lld\n", n, p, q);
            printf("private key %lld\n", (1 + i * phi) / key);
            return 0;
        }
    }
    printf("not a key\n");
    return 1;
}

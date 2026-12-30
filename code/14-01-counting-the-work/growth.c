#include <stdio.h>

/* throws half of the data away each time */
static long long halving(int n)
{
    long long steps = 0;

    for (int left = n; left > 1; left /= 2) {
        steps++;
    }
    return steps;
}

/* looks at everything once */
static long long one_pass(int n)
{
    long long steps = 0;

    for (int i = 0; i < n; i++) {
        steps++;
    }
    return steps;
}

/* looks at everything once, and halves for each one */
static long long pass_and_halving(int n)
{
    long long steps = 0;

    for (int i = 0; i < n; i++) {
        steps += halving(n);
    }
    return steps;
}

/* looks at everything again for each one */
static long long each_with_each(int n)
{
    long long steps = 0;

    for (int i = 0; i < n; i++) {
        for (int k = 0; k < n; k++) {
            steps++;
        }
    }
    return steps;
}

int main(void)
{
    printf("%6s %8s %8s %13s %13s\n", "n", "halving", "one pass", "pass+halving", "each w. each");
    for (int n = 16; n <= 4096; n *= 4) {
        printf("%6d %8lld %8lld %13lld %13lld\n", n, halving(n), one_pass(n),
               pass_and_halving(n), each_with_each(n));
    }
    return 0;
}

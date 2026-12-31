/* A TOY in the style of ECDSA, with tiny numbers. */
#include <stdio.h>

enum { Q = 101, SECRET = 73, R = 29 };          /* R belongs to the secret number k */

/* The number x for which a * x leaves the remainder 1 when divided by Q. */
static int inverse(int a)
{
    int x = 1;

    while (a * x % Q != 1) {
        x++;
    }
    return x;
}

static int sign(int hash, int k)
{
    return (hash + SECRET * R) % Q * inverse(k) % Q;
}

int main(void)
{
    int k = 44;                                 /* should be new each time, but is not */
    int h1 = 15;
    int h2 = 60;
    int s1 = sign(h1, k);
    int s2 = sign(h2, k);

    printf("public: h1 %d, s1 %d, h2 %d, s2 %d, r %d\n", h1, s1, h2, s2, R);

    /* The attacker: subtracting the two equations leaves only k. */
    int found_k = (h2 - h1 + Q) % Q * inverse((s2 - s1 + Q) % Q) % Q;
    int found_secret = ((s1 * found_k - h1) % Q + Q) % Q * inverse(R) % Q;

    printf("found: k %d, secret key %d\n", found_k, found_secret);
    return 0;
}

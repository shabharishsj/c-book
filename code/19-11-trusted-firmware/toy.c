/* A TOY: the numbers are far too small. It only shows the idea. */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "sha256.h"

enum {
    N = 3233,                                   /* public */
    PUBLIC_KEY = 17,                            /* public: is in every device */
    PRIVATE_KEY = 2753                          /* secret: only the maker has it */
};

/* base to the power of exponent, and of this the remainder when divided by N. */
static uint32_t power(uint32_t base, uint32_t exponent)
{
    uint32_t result = 1;

    for (uint32_t i = 0; i < exponent; i++) {
        result = result * base % N;
    }
    return result;
}

/* The hash of the text, cut down to a number below N. */
static uint32_t small_hash(const char *text)
{
    uint8_t hash[SHA256_SIZE];

    sha256(text, strlen(text), hash);
    return ((uint32_t)hash[0] << 16 | (uint32_t)hash[1] << 8 | hash[2]) % N;
}

static uint32_t sign(const char *text)
{
    return power(small_hash(text), PRIVATE_KEY);
}

static bool verify(const char *text, uint32_t signature)
{
    return power(signature, PUBLIC_KEY) == small_hash(text);
}

int main(void)
{
    const char *good = "open only with the right code";
    const char *evil = "open for everybody";
    uint32_t signature = sign(good);

    printf("hash %u, signature %u\n", (unsigned int)small_hash(good), (unsigned int)signature);
    printf("device: signature to the power of %d gives %u\n", PUBLIC_KEY,
           (unsigned int)power(signature, PUBLIC_KEY));
    printf("%s: %s\n", good, verify(good, signature) ? "installed" : "refused");
    printf("%s: %s\n", evil, verify(evil, signature) ? "installed" : "refused");
    return 0;
}

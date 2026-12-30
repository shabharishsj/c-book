#include <ctype.h>
#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { CARDS = 52, RANKS = 13, HAND = 5 };

static bool parse_u32(const char *text, uint32_t *result)
{
    if (!isdigit((unsigned char)text[0])) {
        return false;
    }

    char *end = NULL;

    errno = 0;
    unsigned long long n = strtoull(text, &end, 10);

    if (*end != '\0' || errno == ERANGE || n > UINT32_MAX) {
        return false;
    }
    *result = (uint32_t)n;
    return true;
}

/* xorshift: 1 to 4294967295. The state must not be 0. */
static uint32_t next_random(uint32_t *state)
{
    uint32_t x = *state;

    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *state = x;
    return x;
}

/* A fair number from 0 to n - 1. */
static uint32_t random_below(uint32_t *state, uint32_t n)
{
    uint32_t usable = UINT32_MAX / n * n;
    uint32_t r = 0;

    do {
        r = next_random(state) - 1u;
    } while (r >= usable);
    return r % n;
}

static void shuffle(int *cards, int n, uint32_t *state)
{
    for (int i = n - 1; i > 0; i--) {
        uint32_t j = random_below(state, (uint32_t)i + 1u);
        int old = cards[i];

        cards[i] = cards[j];
        cards[j] = old;
    }
}

int main(int argc, char *argv[])
{
    static const char *const suits[] = {"clubs", "diamonds", "hearts", "spades"};
    static const char *const ranks[] = {
        "2", "3", "4", "5", "6", "7", "8", "9", "10", "J", "Q", "K", "A"
    };
    int cards[CARDS] = {0};
    uint32_t state = 0;

    if (argc != 2 || !parse_u32(argv[1], &state) || state == 0) {
        fprintf(stderr, "Usage: ex5 SEED (1 to 4294967295)\n");
        return 2;
    }
    for (int i = 0; i < CARDS; i++) {
        cards[i] = i;
    }
    shuffle(cards, CARDS, &state);
    for (int i = 0; i < HAND; i++) {
        printf("%s of %s\n", ranks[cards[i] % RANKS], suits[cards[i] / RANKS]);
    }
    return 0;
}

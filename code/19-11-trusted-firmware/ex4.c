#include <ctype.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint64_t power(uint64_t base, uint64_t exponent, uint64_t n)
{
    uint64_t result = 1 % n;

    for (base %= n; exponent > 0; exponent >>= 1) {
        if (exponent & 1) {
            result = result * base % n;
        }
        base = base * base % n;
    }
    return result;
}

static uint64_t hash_of(const char *text, uint64_t n)
{
    uint64_t hash = 7 % n;

    for (; *text != '\0'; text++) {
        hash = (hash * 31 + (unsigned char)*text) % n;
    }
    return hash;
}

/* A number at the beginning of the text, up to most. end: behind it. */
static bool parse(const char *text, unsigned long long most, uint64_t *value, char **end)
{
    unsigned long long n = strtoull(text, end, 10);

    *value = n;
    return isdigit((unsigned char)text[0]) && n <= most;
}

int main(int argc, char *argv[])
{
    char line[220];
    char *end = NULL;
    uint64_t n = 0;
    uint64_t key = 0;
    bool all = true;

    if (argc != 3 || !parse(argv[1], 1000000000, &n, &end) || *end != '\0' || n < 2
        || !parse(argv[2], 1000000000, &key, &end) || *end != '\0' || key < 1) {
        fprintf(stderr, "Usage: ex4 N KEY\n");
        return 2;
    }
    for (int number = 1; fgets(line, sizeof line, stdin) != NULL; number++) {
        uint64_t signature = 0;

        line[strcspn(line, "\n")] = '\0';
        if (!parse(line, n - 1, &signature, &end) || *end != ' ') {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }

        const char *text = end + 1;
        bool genuine = power(signature, key, n) == hash_of(text, n);

        printf("%s: %s\n", genuine ? "genuine" : "FORGED", text);
        all = all && genuine;
    }
    return all ? 0 : 1;
}

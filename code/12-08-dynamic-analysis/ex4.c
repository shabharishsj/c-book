#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { ZONE = 8, PATTERN = 0xA5 };

/* A piece with a guarded zone behind it. NULL if there is no memory. */
static void *guard_malloc(size_t size)
{
    unsigned char *p = malloc(size + ZONE);

    if (p != NULL) {
        memset(p + size, PATTERN, ZONE);
    }
    return p;
}

/* How many bytes behind the end were written? */
static int guard_check(const void *piece, size_t size)
{
    const unsigned char *zone = (const unsigned char *)piece + size;

    for (int i = ZONE; i > 0; i--) {
        if (zone[i - 1] != PATTERN) {
            return i;
        }
    }
    return 0;
}

static int guard_free(void *piece, size_t size)
{
    int damage = guard_check(piece, size);

    free(piece);
    return damage;
}

int main(void)
{
    char word[100] = "";
    size_t size = 0;

    if (scanf("%zu %99s", &size, word) != 2) {
        fprintf(stderr, "usage: SIZE WORD\n");
        return EXIT_FAILURE;
    }

    char *text = guard_malloc(size);

    if (text == NULL) {
        fprintf(stderr, "no memory\n");
        return EXIT_FAILURE;
    }
    strcpy(text, word);

    int damage = guard_free(text, size);

    if (damage == 0) {
        printf("fine\n");
    } else {
        printf("%d byte%s too far\n", damage, damage == 1 ? "" : "s");
    }
    return EXIT_SUCCESS;
}

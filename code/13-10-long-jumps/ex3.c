#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static jmp_buf place;

/* Jumps if there is a '!' in the text. */
static void parse(const char *text)
{
    if (strchr(text, '!') != NULL) {
        longjmp(place, 1);
    }
}

/* Returns how many texts were parsed before the first mistake. */
static int load(const char *const texts[], int count)
{
    char *volatile buffer = NULL;       /* both are needed after the jump */
    volatile int good = 0;

    if (setjmp(place) != 0) {
        free(buffer);
        return good;
    }
    for (int i = 0; i < count; i++) {
        buffer = malloc(strlen(texts[i]) + 1);
        if (buffer == NULL) {
            return good;
        }
        strcpy(buffer, texts[i]);
        parse(buffer);
        free(buffer);
        buffer = NULL;
        good++;
    }
    return good;
}

int main(void)
{
    const char *const all_good[] = {"one", "two", "three"};
    const char *const one_bad[] = {"one", "two", "th!ree"};

    printf("%d\n", load(all_good, 3));
    printf("%d\n", load(one_bad, 3));
    return 0;
}

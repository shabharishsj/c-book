#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    const char *const texts[] = {"0", "zero", "12", "12 apples", "1e3", ""};

    printf("%-12s %5s  %6s  %s\n", "text", "atoi", "strtol", "left over");
    for (int i = 0; i < 6; i++) {
        char *end = NULL;
        long n = strtol(texts[i], &end, 10);

        printf("%-12s %5d  %6ld  [%s]%s\n", texts[i], atoi(texts[i]), n, end,
               end == texts[i] ? "  no number at all" : "");
    }
    return 0;
}

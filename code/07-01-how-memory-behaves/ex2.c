#include <stdio.h>

int hits = 10;                      /* 0: where is hits? */
static double sums[100];            /* 1: where is sums? */

int twice(int x)                    /* 2: where is x? */
{                                   /* 3: where is twice itself? */
    static int calls = 1;           /* 4: where is calls? */

    calls++;
    return 2 * x;
}

/* char *text = malloc(20);         in a function:
                                       5: where is text?
                                       6: where are the 20 bytes?
   const char *s = "hello";            7: where are the letters? */

int main(void)
{
    const char *answers[8] = {"data", "BSS", "stack", "code", "data", "stack", "heap", "read-only"};
    unsigned int sum = 0;

    for (unsigned int i = 0; i < 8; i++) {
        for (const char *p = answers[i]; *p != '\0'; p++) {
            sum = sum * 31 + (unsigned char)*p + i;
        }
    }
    printf("%s\n", sum == 0 ? "write your answers first" : "checksum:");
    printf("%u\n", sum);
    return twice(0) + (int)sums[0] + hits - 10;
}

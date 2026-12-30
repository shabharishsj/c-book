#include <stdio.h>

int main(void)
{
    int score = 12;
    int *best = NULL;

    printf("%s\n", best == NULL ? "nobody yet" : "somebody");

    best = &score;
    if (best != NULL) {
        printf("%d\n", *best);
    }
    return 0;
}

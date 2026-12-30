#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { PICK = 6, HIGHEST = 49, DRAWS = 10000 };

static void draw(int numbers[PICK])
{
    int balls[HIGHEST] = {0};

    for (int i = 0; i < HIGHEST; i++) {
        balls[i] = i + 1;
    }
    for (int i = 0; i < PICK; i++) {
        int left = HIGHEST - i;
        int k = rand() % left;

        numbers[i] = balls[k];
        balls[k] = balls[left - 1];     /* the last ball fills the gap */
    }
}

int main(void)
{
    int old[PICK] = {0};
    int now[PICK] = {0};
    bool twice = false;
    int same = 0;
    int smallest = HIGHEST;
    int largest = 0;

    srand(1);
    for (int d = 0; d < DRAWS; d++) {
        draw(now);
        for (int i = 0; i < PICK; i++) {
            smallest = now[i] < smallest ? now[i] : smallest;
            largest = now[i] > largest ? now[i] : largest;
            for (int k = 0; k < i; k++) {
                twice = twice || now[i] == now[k];
            }
        }
        same += memcmp(old, now, sizeof now) == 0;
        memcpy(old, now, sizeof now);
    }
    printf("%s\n", twice ? "a number came twice" : "no number twice");
    printf("from %d to %d\n", smallest, largest);
    printf("%s\n", same > 10 ? "always the same draw" : "draws differ");
    return 0;
}

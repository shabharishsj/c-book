#include <stdio.h>

enum kind { HARD, FIRM, SOFT };
enum { RUNS = 5, DEADLINE = 100 };              /* milliseconds */

static void judge(const char *name, enum kind kind, const int response[])
{
    int late = 0;

    for (int i = 0; i < RUNS; i++) {
        late += response[i] > DEADLINE;
    }
    printf("%s: %d of %d late, ", name, late, RUNS);
    switch (kind) {
    case HARD:
        printf("%s\n", late > 0 ? "the device has failed" : "good");
        break;
    case FIRM:
        printf("%d results used, %d thrown away\n", RUNS - late, late);
        break;
    case SOFT:
        printf("all %d results used, some annoyed users\n", RUNS);
        break;
    }
}

int main(void)
{
    const int response[RUNS] = {40, 35, 120, 30, 45};

    judge("stop the saw", HARD, response);
    judge("play sound", FIRM, response);
    judge("draw the menu", SOFT, response);
    return 0;
}

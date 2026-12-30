#include <stdio.h>
#include "history.h"

int main(void)
{
    struct history inside = {0};
    int average = 0;

    if (!history_average(&inside, &average)) {
        printf("no readings yet\n");
    }
    for (int t = 200; t <= 250; t += 10) {
        history_add(&inside, t);
    }
    if (history_average(&inside, &average)) {
        printf("average of %d readings: %d\n", history_count(&inside), average);
    }
    return 0;
}

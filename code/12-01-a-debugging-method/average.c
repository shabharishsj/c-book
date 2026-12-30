#include <stdio.h>

int main(void)
{
    double list[100] = {0};
    int count = 0;
    double total = 0.0;
    int used = 0;

    while (count < 100 && scanf("%lf", &list[count]) == 1) {
        count++;
    }
    /* A: is the list right? */
    for (int i = 0; i < count; i++) {
        if (list[i] > 0) {
            total += list[i];
        }
        used++;
    }
    /* B: are total and used right? */
    printf("%.1f\n", used > 0 ? total / used : 0.0);
    return 0;
}

#include <stdio.h>

int main(void)
{
    const int days[] = {18, 21, 27, 19, 24};
    int limit = 20;
    int above = 0;
    int warmest = days[0];

    for (int i = 0; i < 5; i++) {
        if (days[i] > limit) {
            above++;
        }
        if (days[i] > warmest) {
            warmest = days[i];
        }
    }
    printf("%d of 5 days above %d degrees\n", above, limit);
    printf("warmest: %d\n", warmest);
    if (warmest <= 0) {
        printf("a frosty week\n");
    }
    printf("diary closed\n");
    return 0;
}

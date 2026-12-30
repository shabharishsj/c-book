#include <stdio.h>

int main(void)
{
    for (int i = 0; i < 4; i++) {
        int t = 34 + i * 2;
        if (t >= 41) {
            printf("%d: 3\n", t);
        } else if (t >= 38) {
            printf("%d: 2\n", t);
        } else if (t >= 36) {
            printf("%d: 1\n", t);
        } else {
            printf("%d: 0\n", t);
        }
    }
    return 0;
}

#include <stdio.h>

int main(void)
{
    int n = 100;
    int steps = 0;

    for (int i = 0; i < n; i++) {
        for (int k = i + 1; k < n; k++) {
            steps++;
        }
    }
    for (int i = 1; i < n; i *= 2) {
        steps++;
    }
    printf("%d\n", steps);
    return 0;
}

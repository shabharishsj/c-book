#include <stdio.h>

int main(void)
{
    int x = 5;
    int assignments = 0;
    int changes = 0;

    for (int i = 0; i < 4; i++) {
        int old = x;

        x = x > 3 ? x - 2 : 3;
        assignments++;
        if (x != old) {
            printf("x: %d -> %d\n", old, x);
            changes++;
        }
    }
    printf("x = %d after %d assignments, %d changes\n", x, assignments, changes);
    return 0;
}

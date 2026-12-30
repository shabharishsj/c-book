#include <stdio.h>

int main(void)
{
    int a[5] = {1, 2, 3, 4, 5};
    int count = 0;

    for (int *p = a; p != a + 5; p += 2) {
        count++;
        if (count > 100) {
            printf("Emergency stop\n");
            break;
        }
    }
    return 0;
}

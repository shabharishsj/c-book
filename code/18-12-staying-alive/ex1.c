#include <stdio.h>

int main(void)
{
    const char *story = "F..F...F....F.F";
    int left = 3;

    for (int i = 0; story[i] != '\0'; i++) {
        if (story[i] == 'F') {
            left = 3;
            continue;
        }
        left--;
        if (left == 0) {
            printf("reset at %d\n", i);
            left = 3;
        }
    }
    return 0;
}

#include <stdio.h>

int main(void)
{
    int fetches = 0;
    int line = -1;

    for (int i = 0; i < 64; i += 16) {
        if (i / 16 != line) {
            line = i / 16;
            fetches++;
        }
    }
    printf("%d fetches\n", fetches);
    return 0;
}

#include <stdio.h>

int main(void)
{
    int count = 10;
    int rounds = (count + 3) / 4;
    int done = 0;

    switch (count % 4) {
    case 0:
        do {
            done++;
            /* fall through */
    case 3:
            done++;
            /* fall through */
    case 2:
            done++;
            /* fall through */
    case 1:
            done++;
            rounds--;
        } while (rounds > 0);
        break;
    default:
        break;
    }

    printf("%d\n", done);
    return 0;
}

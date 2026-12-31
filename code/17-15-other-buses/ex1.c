#include <stdio.h>

int main(void)
{
    const long sound = 44100L * 2 * 16;                 /* bits per second */
    const long picture = 320L * 240 * 16 * 25;

    printf("sound %ld kbit/s\n", sound / 1000);
    printf("picture %ld kbit/s\n", picture / 1000);
    printf("%s\n", sound < 12000000 * 8 / 10 ? "fits" : "does not fit");
    printf("%s\n", picture < 12000000 * 8 / 10 ? "fits" : "does not fit");
    return 0;
}

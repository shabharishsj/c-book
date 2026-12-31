/* BROKEN - do not copy */
#include <stdio.h>

int main(void)
{
    FILE *file = fopen("/dev/full", "w");       /* a disk that is always full */

    if (file == NULL) {
        return 1;
    }
    if (fprintf(file, "minutes 15\n") < 0) {
        printf("cannot write\n");
        return 1;
    }
    printf("settings saved\n");
    fclose(file);
    return 0;
}

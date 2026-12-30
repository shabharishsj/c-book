#include <stdio.h>
#include <stdlib.h>

enum mode { OFF, HEATING, COOLING };

int main(void)
{
    int count = 3;
    enum mode *modes = (enum mode *)malloc(count * sizeof *modes);

    if (modes == NULL) {
        return 1;
    }
    for (int i = 0; i < count; i++) {
        modes[i] = (enum mode)i;
    }
    printf("%d %d\n", modes[0], modes[2]);
    free(modes);
    return 0;
}

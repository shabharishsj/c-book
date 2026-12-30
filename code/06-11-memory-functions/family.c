#include <stdio.h>
#include <string.h>

int main(void)
{
    double source[3] = {1.5, 2.5, 3.5};
    double target[3];
    char line[11];

    memcpy(target, source, sizeof target);
    printf("%.1f %.1f\n", target[0], target[2]);
    printf("equal: %d\n", memcmp(target, source, sizeof target) == 0);

    memset(line, '=', 10);
    line[10] = '\0';
    printf("%s\n", line);
    return 0;
}

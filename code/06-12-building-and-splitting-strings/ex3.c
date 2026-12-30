#include <stdio.h>

int main(void)
{
    const char *lines[] = {"volume=7", "light=120", "colour", "speed=fast"};
    char name[8] = "";
    int value = 0;

    for (int i = 0; i < 4; i++) {
        if (sscanf(lines[i], "%7[^=]=%d", name, &value) == 2) {
            printf("%s -> %d\n", name, value);
        } else {
            printf("bad line: %s\n", lines[i]);
        }
    }
    return 0;
}

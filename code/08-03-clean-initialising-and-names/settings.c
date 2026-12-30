#include <stdio.h>

struct settings {
    int volume;
    int brightness;
    int contrast;       /* new since yesterday */
    int timeout;
};

int main(void)
{
    struct settings night = {2, 10, 300, 0};

    printf("volume %d\n", night.volume);
    printf("brightness %d\n", night.brightness);
    printf("contrast %d\n", night.contrast);
    printf("timeout %d s\n", night.timeout);
    return 0;
}

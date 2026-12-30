#include <stdio.h>

struct settings {
    int volume;
    int brightness;
    int contrast;
    int timeout;
};

int main(void)
{
    struct settings night = {
        .volume = 2,
        .brightness = 10,
        .timeout = 300
    };

    printf("%d %d %d %d\n", night.volume, night.brightness, night.contrast, night.timeout);
    return 0;
}

#include <stdio.h>

#define LIGHTS(X) \
    X(red, 30) \
    X(yellow, 3) \
    X(green, 25)

#define AS_ENUM(name, seconds) LIGHT_ ## name,
#define AS_NAME(name, seconds) #name,
#define AS_SECONDS(name, seconds) seconds,

enum light { LIGHTS(AS_ENUM) LIGHT_COUNT };

static const char *const names[] = { LIGHTS(AS_NAME) };
static const int seconds[] = { LIGHTS(AS_SECONDS) };

int main(void)
{
    for (int i = 0; i < LIGHT_COUNT; i++) {
        printf("%d %s %d\n", i, names[i], seconds[i]);
    }
    return 0;
}

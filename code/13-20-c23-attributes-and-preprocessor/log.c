#include <stdio.h>

#define LOG(format, ...) \
    printf("line %d: " format "\n", __LINE__ __VA_OPT__(,) __VA_ARGS__)

int main(void)
{
    LOG("ready");
    LOG("%d degrees", 20);
    return 0;
}

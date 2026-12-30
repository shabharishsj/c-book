#include <inttypes.h>
#include <stdio.h>

int main(void)
{
    uint8_t level = 200;
    int32_t height = -431;
    uint64_t distance = 149597870700;

    printf("level:    %d\n", level);
    printf("height:   %" PRId32 " m\n", height);
    printf("distance: %" PRIu64 " m\n", distance);
    return 0;
}

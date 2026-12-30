#include <stdio.h>
#include <string.h>

int main(void)
{
    const float values[3] = {20.1F, 21.0F, 19.5F};
    unsigned char packet[32] = {0};

    memcpy(packet, "temp:", 5);
    memcpy(packet + 5, values, 3);

    float *back = (float *)(packet + 5);

    printf("%s", (char *)packet);
    for (int i = 0; i < 3; i++) {
        printf(" %.1f", back[i]);
    }
    printf("\n");
    return 0;
}

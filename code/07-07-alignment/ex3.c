#include <stdio.h>
#include <string.h>

int main(void)
{
    const float values[3] = {20.5F, 21.0F, 19.5F};
    unsigned char packet[32] = {0};
    float back[3] = {0.0F};

    memcpy(packet, "temp:", 5);
    memcpy(packet + 5, values, sizeof values);

    memcpy(back, packet + 5, sizeof back);

    printf("%.5s", (char *)packet);
    for (int i = 0; i < 3; i++) {
        printf(" %.1f", back[i]);
    }
    printf("\n");
    return 0;
}

#include <stdbool.h>
#include <stdio.h>

static bool make_packet(const char *content, char *packet, size_t size)
{
    unsigned char sum = 0;
    int length = 0;

    for (const char *p = content; *p != '\0'; p++) {
        sum = (unsigned char)(sum + (unsigned char)*p);
    }
    length = snprintf(packet, size, "$%s#%02x", content, sum);
    return length >= 0 && (size_t)length < size;
}

int main(void)
{
    const char *const contents[] = {"m0,4", "OK", "", "m20000010,4", "this one is too long"};

    for (int i = 0; i < 5; i++) {
        char packet[20];

        if (make_packet(contents[i], packet, sizeof packet)) {
            printf("%s\n", packet);
        } else {
            printf("does not fit\n");
        }
    }
    return 0;
}

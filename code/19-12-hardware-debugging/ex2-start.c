#include <stdbool.h>
#include <stdio.h>

static bool make_packet(const char *content, char *packet, size_t size)
{
    /* TODO */
    (void)content;
    (void)packet;
    (void)size;
    return false;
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

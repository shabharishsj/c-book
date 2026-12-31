#include <pty.h>
#include <stdio.h>
#include <unistd.h>

int main(void)
{
    const unsigned char sent[] = {65, 13, 66, 3, 17, 67, 10};
    unsigned char got[50];
    int device = -1;
    int port = -1;

    if (openpty(&device, &port, NULL, NULL, NULL) == -1) {
        perror("openpty");
        return 1;
    }
    if (write(device, sent, sizeof sent) != sizeof sent) {
        return 1;
    }

    ssize_t count = read(port, got, sizeof got);

    for (ssize_t i = 0; i < count; i++) {
        printf("%d ", got[i]);
    }
    printf("\n");
    close(port);
    close(device);
    return 0;
}

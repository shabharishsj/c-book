#include <pty.h>
#include <stdio.h>
#include <unistd.h>
#include "serial.h"

int main(void)
{
    const unsigned char sent[] = {65, 13, 66, 3, 17, 67, 10};
    unsigned char got[50];
    size_t done = 0;
    int device = -1;
    int port = -1;

    if (openpty(&device, &port, NULL, NULL, NULL) == -1 || !serial_set_raw(port, 115200)) {
        perror("arrived");
        return 1;
    }
    if (write(device, sent, sizeof sent) != sizeof sent) {
        return 1;
    }
    while (done < sizeof sent) {
        ssize_t count = read(port, got + done, sizeof got - done);

        if (count <= 0) {
            return 1;
        }
        done += (size_t)count;
    }
    for (size_t i = 0; i < done; i++) {
        printf("%d ", got[i]);
    }
    printf("\n");
    close(port);
    close(device);
    return 0;
}

#include <stdint.h>
#include <stdio.h>
#include <sys/random.h>

int main(void)
{
    uint8_t key[16] = {0};

    if (getrandom(key, sizeof key, 0) != (ssize_t)sizeof key) {
        perror("getrandom");
        return 1;
    }
    for (size_t i = 0; i < sizeof key; i++) {
        printf("%02x", key[i]);
    }
    printf("\n");
    return 0;
}

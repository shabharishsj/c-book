#include <stdio.h>

void print_bytes(const void *data, size_t size)
{
    const unsigned char *p = data;

    for (size_t i = 0; i < size; i++) {
        printf("%02x ", p[i]);
    }
    printf("\n");
}

int main(void)
{
    int number = 1000;
    char text[] = "Hi!";
    double half = 0.5;

    print_bytes(&number, sizeof number);
    print_bytes(text, sizeof text);
    print_bytes(&half, sizeof half);
    return 0;
}

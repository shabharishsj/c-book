#include <stdio.h>

int main(void)
{
    double product = 77.1 * 850;
    const unsigned char *bytes = (const unsigned char *)&product;

    printf("%.17g\n", product);
    for (size_t i = 0; i < sizeof product; i++) {
        printf("%02x ", (unsigned int)bytes[i]);
    }
    printf("\n");
    return 0;
}

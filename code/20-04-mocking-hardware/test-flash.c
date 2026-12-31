#include <stdio.h>

#include "flash.h"
#include "spi-mock.h"

int main(void)
{
    int right = 0;

    printf("erase:\n");
    spi_expect("S 06 R S 20 01 20 00 R");
    flash_erase_sector(0x012000);
    right += spi_verify();

    printf("write:\n");
    spi_expect("S 06 R S 02 01 20 05 5A R");
    flash_write_byte(0x012005, 0x5A);
    right += spi_verify();

    printf("%d of 2 right\n", right);
    return right == 2 ? 0 : 1;
}

#include <stdio.h>
#include "flash.h"

int main(void)
{
    char text[8] = "";

    printf("id %06X\n", (unsigned)flash_id());
    flash_read(11, text, sizeof text - 1);
    printf("%s\n", text);
    return 0;
}

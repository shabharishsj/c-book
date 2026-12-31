#include <stdio.h>
#include "fake.h"
#include "reg.h"

enum { OUTPUT = 1, LAMP = 5 };

int main(void)
{
    fake_reset();
    reg_write(&fake_port.mode, reg_read(&fake_port.mode) | OUTPUT << LAMP);
    reg_write(&fake_port.out, reg_read(&fake_port.out) | 1u << LAMP);
    printf("%c\n", fake_level(LAMP));
    return 0;
}

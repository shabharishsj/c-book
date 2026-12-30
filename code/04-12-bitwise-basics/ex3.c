#include <stdio.h>

enum { MAY_READ = 1 << 0, MAY_WRITE = 1 << 1, IS_ADMIN = 1 << 2 };

void print_rights(unsigned int rights)
{
    printf("read %d, write %d, admin %d\n", (rights & MAY_READ) != 0,
           (rights & MAY_WRITE) != 0, (rights & IS_ADMIN) != 0);
}

int main(void)
{
    unsigned int rights = MAY_READ | IS_ADMIN;

    rights &= ~(unsigned int)IS_ADMIN;
    print_rights(rights);

    rights |= MAY_WRITE;
    print_rights(rights);
    return 0;
}

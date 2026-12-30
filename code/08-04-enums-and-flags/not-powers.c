#include <stdio.h>

enum right {
    RIGHT_READ = 1,
    RIGHT_WRITE,
    RIGHT_DELETE,
    RIGHT_ADMIN
};

int main(void)
{
    unsigned int rights = RIGHT_READ | RIGHT_WRITE;

    if (rights & RIGHT_DELETE) {
        printf("All files deleted.\n");
    }
    return 0;
}

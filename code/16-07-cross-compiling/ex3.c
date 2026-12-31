#include <stdbool.h>
#include <stdio.h>

enum { FLASH = 64 * 1024, RAM = 20 * 1024 };

struct build {
    int text;
    int data;
    int bss;
    int stack;                          /* the largest depth, measured */
};

static bool fits(const struct build *b)
{
    int flash = b->text + b->data;              /* the starting values, too */
    int ram = b->data + b->bss + b->stack;

    printf("flash %d of %d, ram %d of %d: ", flash, FLASH, ram, RAM);
    return flash <= FLASH && ram <= RAM;
}

int main(void)
{
    const struct build small = {30000, 500, 9000, 2000};
    const struct build large = {65000, 1200, 17000, 3000};

    printf("%s\n", fits(&small) ? "fits" : "too large");
    printf("%s\n", fits(&large) ? "fits" : "too large");
    return 0;
}

#include <stdio.h>

struct sizes {
    long text;
    long data;
    long bss;
};

int main(void)
{
    const struct sizes program = {12000, 500, 3000};
    long flash = program.text + program.data;
    long ram = program.data + program.bss;

    printf("flash %ld, ram %ld\n", flash, ram);
    return 0;
}

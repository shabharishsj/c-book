#include <stdio.h>

struct sizes {
    long text;
    long data;
    long bss;
};

static void report(const char *name, long used, long available)
{
    long percent = used * 100 / available;

    printf("%s %ld of %ld (%ld%%), %ld free%s\n", name, used, available,
           percent, available - used, percent > 80 ? " careful" : "");
}

int main(void)
{
    const struct sizes program = {12000, 500, 3000};

    report("flash", program.text + program.data, 16384);
    report("ram", program.data + program.bss, 4096);
    return 0;
}

#include <stdbool.h>
#include <stdio.h>

/* Prints a temperature that is given in tenths of a degree. */
void print_tenths(int tenths)
{
    printf("%d.%d", tenths / 10, tenths % 10);
}

void print_status(int room, int target, bool heating)
{
    printf("Room ");
    print_tenths(room);
    printf(", target ");
    print_tenths(target);
    printf(", heating %s\n", heating ? "on" : "off");
}

int main(void)
{
    print_status(180, 200, false);
    print_status(206, 200, true);
    return 0;
}

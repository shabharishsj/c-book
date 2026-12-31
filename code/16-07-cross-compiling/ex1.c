#include <stdio.h>

int main(void)
{
    int text = 100 * 4;                 /* table */
    int data = 10 * 4;                  /* limits */
    int bss = 256 * 4 + 4;              /* buffer and calls */

    printf("flash %d\n", text + data);
    printf("ram %d\n", data + bss);
    return 0;
}

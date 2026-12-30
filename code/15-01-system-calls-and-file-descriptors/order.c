#include <stdio.h>
#include <unistd.h>

int main(void)
{
    printf("first\n");
    if (write(1, "second\n", 7) != 7) {
        return 1;
    }
    return 0;
}

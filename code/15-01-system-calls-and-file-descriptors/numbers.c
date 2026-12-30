#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>

int main(void)
{
    int a = open("/dev/null", O_RDONLY);
    int b = open("/dev/null", O_RDONLY);

    printf("a = %d, b = %d\n", a, b);
    close(a);

    int c = open("/dev/null", O_RDONLY);

    printf("after closing a: c = %d\n", c);
    close(b);
    close(c);
    return 0;
}

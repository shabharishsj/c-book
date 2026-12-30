#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>

int main(void)
{
    int a = open("/dev/null", O_RDONLY);
    int b = open("/dev/null", O_RDONLY);
    int c = open("/dev/null", O_RDONLY);

    printf("%d %d %d\n", a, b, c);
    close(b);
    close(a);

    int d = open("/dev/null", O_RDONLY);
    int e = open("/dev/null", O_RDONLY);
    int f = open("/dev/null", O_RDONLY);

    printf("%d %d %d\n", d, e, f);
    close(c);
    printf("%d\n", close(c));
    close(d);
    close(e);
    close(f);
    printf("%d\n", open("no-such-file", O_RDONLY));
    return 0;
}

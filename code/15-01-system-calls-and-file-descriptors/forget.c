#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>

int main(void)
{
    int opened = 0;

    while (open("/dev/null", O_RDONLY) != -1) {
        opened++;
    }
    perror("open");
    printf("it worked %d times\n", opened);
    return 0;
}

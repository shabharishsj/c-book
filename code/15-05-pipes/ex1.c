#include <stdio.h>
#include <unistd.h>

int main(void)
{
    int ends[2];
    char buffer[4];

    if (pipe(ends) == -1 || write(ends[1], "abcdef", 6) != 6) {
        return 1;
    }

    int second = dup(ends[1]);

    printf("%zd\n", read(ends[0], buffer, sizeof buffer));
    close(ends[1]);
    printf("%zd\n", read(ends[0], buffer, sizeof buffer));
    close(second);
    printf("%zd\n", read(ends[0], buffer, sizeof buffer));
    close(ends[0]);
    return 0;
}

#include <stdio.h>
#include <stdlib.h>

int main(int argc, char *argv[])
{
    if (argc == 3 && atoi(argv[2]) != 0) {
        printf("%d\n", atoi(argv[1]) / atoi(argv[2]));
    }
    return 0;
}

#include <stdio.h>
#include <stdlib.h>

int main(int argc, char *argv[])
{
    if (argc != 2) {
        fprintf(stderr, "Usage: status NUMBER\n");
        return 2;
    }
    exit((int)strtol(argv[1], NULL, 10));
}

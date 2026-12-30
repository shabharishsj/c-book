#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

int main(int argc, char *argv[])
{
    const char *times = "1";
    bool upper = false;
    int option = 0;

    while ((option = getopt(argc, argv, "n:u")) != -1) {
        switch (option) {
        case 'n':
            times = optarg;             /* the value of the option */
            break;
        case 'u':
            upper = true;
            break;
        default:                        /* getopt has already printed a message */
            fprintf(stderr, "Usage: %s [-n NUMBER] [-u] TEXT...\n", argv[0]);
            return 2;
        }
    }
    printf("times %s, upper %d\n", times, (int)upper);
    for (int i = optind; i < argc; i++) {
        printf("text %s\n", argv[i]);
    }
    return 0;
}

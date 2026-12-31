#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "net.h"

int main(int argc, char *argv[])
{
    char answer[100];

    if (argc < 4) {
        fprintf(stderr, "Usage: ask ADDRESS PORT TEXT...\n");
        return 2;
    }

    int fd = tcp_connect(argv[1], (uint16_t)atoi(argv[2]));

    if (fd == -1) {
        perror("ask");
        return 1;
    }
    for (int i = 3; i < argc; i++) {
        if (!send_all(fd, argv[i], strlen(argv[i])) || !send_all(fd, "\n", 1)
            || !read_line(fd, answer, sizeof answer)) {
            printf("the server is gone\n");
            break;
        }
        printf("%s\n", answer);
    }
    close(fd);
    return 0;
}

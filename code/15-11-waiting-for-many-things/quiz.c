#include <poll.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

int main(void)
{
    struct pollfd keyboard = {.fd = STDIN_FILENO, .events = POLLIN};
    char answer[50] = "";

    printf("What is 7 * 8? You have 3 seconds: ");
    fflush(stdout);
    if (poll(&keyboard, 1, 3000) == 0) {
        printf("too late!\n");
        return 1;
    }

    ssize_t got = read(STDIN_FILENO, answer, sizeof answer - 1);

    printf("%s\n", got > 0 && strcmp(answer, "56\n") == 0 ? "right" : "wrong");
    return 0;
}

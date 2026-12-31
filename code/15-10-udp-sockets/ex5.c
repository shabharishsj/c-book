#include <arpa/inet.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <sys/wait.h>
#include <unistd.h>

enum { PIECE = 4, MOST = 1000, LOSE = 3 };

/* Like send, but every third message is lost. */
static void bad_send(int fd, const void *data, size_t size)
{
    static int count = 0;

    count++;
    if (count % LOSE != 0) {
        send(fd, data, size, 0);
    }
}

static void set_limit(int fd, int ms)
{
    struct timeval limit = {.tv_sec = ms / 1000, .tv_usec = ms % 1000 * 1000};

    setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &limit, sizeof limit);
}

/* Two sockets that are connected with each other. */
static bool make_pair(int fds[2])
{
    struct sockaddr_in a[2];
    socklen_t size = sizeof a[0];

    for (int i = 0; i < 2; i++) {
        a[i] = (struct sockaddr_in){.sin_family = AF_INET};
        a[i].sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        fds[i] = socket(AF_INET, SOCK_DGRAM, 0);
        if (fds[i] == -1 || bind(fds[i], (struct sockaddr *)&a[i], size) == -1
            || getsockname(fds[i], (struct sockaddr *)&a[i], &size) == -1) {
            return false;
        }
    }
    return connect(fds[0], (struct sockaddr *)&a[1], size) == 0
           && connect(fds[1], (struct sockaddr *)&a[0], size) == 0;
}

static void receive_text(int fd)
{
    char text[MOST + 1] = "";
    size_t length = 0;
    uint8_t expected = 0;
    bool finished = false;
    uint8_t m[1 + PIECE];
    ssize_t got = 0;

    set_limit(fd, 5000);
    while ((got = recv(fd, m, sizeof m, 0)) >= 1) {
        bad_send(fd, m, 1);                     /* confirm, also a second time */
        if (finished || m[0] != expected) {
            continue;                           /* we already have this one */
        }
        expected++;
        if (got == 1) {
            finished = true;
            set_limit(fd, 200);                 /* stay for a while */
        } else if (length + (size_t)got - 1 <= MOST) {
            memcpy(text + length, m + 1, (size_t)got - 1);
            length += (size_t)got - 1;
        }
    }
    printf("received: %.*s\n", (int)length, text);
    fflush(stdout);
}

/* Sends until it is confirmed. Returns the number of attempts. */
static int send_piece(int fd, uint8_t number, const char *data, size_t size)
{
    uint8_t m[1 + PIECE] = {number};
    int attempts = 0;

    memcpy(m + 1, data, size);
    for (;;) {
        uint8_t answer = 0;

        bad_send(fd, m, 1 + size);
        attempts++;
        while (recv(fd, &answer, 1, 0) == 1) {
            if (answer == number) {
                return attempts;
            }
        }
    }
}

int main(int argc, char *argv[])
{
    int fds[2];

    if (argc != 2 || strlen(argv[1]) > MOST) {
        fprintf(stderr, "Usage: ex5 TEXT\n");
        return 2;
    }
    if (!make_pair(fds)) {
        perror("ex5");
        return 1;
    }

    pid_t child = fork();

    if (child == -1) {
        perror("ex5");
        return 1;
    }
    if (child == 0) {
        close(fds[0]);
        receive_text(fds[1]);
        _exit(0);
    }
    close(fds[1]);
    set_limit(fds[0], 20);

    const char *text = argv[1];
    size_t left = strlen(text);
    int messages = 0;
    int pieces = 0;
    uint8_t number = 0;
    size_t size = 0;

    do {
        size = left < PIECE ? left : PIECE;
        messages += send_piece(fds[0], number, text, size);
        number++;
        pieces++;
        text += size;
        left -= size;
    } while (size > 0);
    waitpid(child, NULL, 0);
    printf("%d messages for %d pieces\n", messages, pieces);
    close(fds[0]);
    return 0;
}

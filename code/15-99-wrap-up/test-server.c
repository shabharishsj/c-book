#include <arpa/inet.h>
#include <errno.h>
#include <signal.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <unistd.h>
#include "check.h"

/* Starts the finished program, and talks to it like a stranger. */

enum { PORT = 47190 };

static int connect_patiently(void)
{
    struct sockaddr_in to = {.sin_family = AF_INET, .sin_port = htons(PORT)};

    to.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    for (int i = 0; i < 100; i++) {             /* the server needs a moment */
        int fd = socket(AF_INET, SOCK_STREAM, 0);

        if (connect(fd, (struct sockaddr *)&to, sizeof to) == 0) {
            return fd;
        }
        close(fd);
        usleep(20000);
    }
    return -1;
}

/* Sends, and collects until the answer ends with `end`. */
static bool ask(int fd, const char *question, const char *end, char *answer, size_t size)
{
    size_t length = 0;

    if (send(fd, question, strlen(question), MSG_NOSIGNAL) == -1) {
        return false;
    }
    while (length + 1 < size) {
        ssize_t got = read(fd, answer + length, size - 1 - length);

        if (got <= 0) {
            return false;
        }
        length += (size_t)got;
        answer[length] = '\0';
        if (length >= strlen(end) && strcmp(answer + length - strlen(end), end) == 0) {
            return true;
        }
    }
    return false;
}

static void test_conversation(void)
{
    char answer[1000] = "";
    int silent = connect_patiently();           /* says nothing the whole time */
    int fd = connect_patiently();

    CHECK(silent != -1);
    CHECK(fd != -1);
    CHECK(ask(fd, "status\n", "\n", answer, sizeof answer));
    CHECK(strstr(answer, "target 20.0") != NULL);
    CHECK(ask(fd, "target 21", ".5", answer, 1) == false);      /* half a line */
    CHECK(ask(fd, ".5\n", "\n", answer, sizeof answer));
    CHECK(strcmp(answer, "ok\n") == 0);
    CHECK(ask(fd, "target 99\nmode warm\n", "possible\nnot possible\n", answer, sizeof answer));
    CHECK(ask(fd, "status\n", "\n", answer, sizeof answer));
    CHECK(strstr(answer, "target 21.5") != NULL);
    CHECK(ask(fd, "bye\n", "bye\n", answer, sizeof answer));
    CHECK_INT(0, (int)read(fd, answer, 1));     /* the server has closed */
    close(fd);
    close(silent);
}

/* Many silent visitors must not lock out the next one. */
static void test_crowd(void)
{
    enum { CROWD = 30 };
    int silent[CROWD];
    char answer[1000] = "";

    for (int i = 0; i < CROWD; i++) {
        silent[i] = connect_patiently();
    }

    int fd = connect_patiently();

    CHECK(ask(fd, "status\n", "\n", answer, sizeof answer));
    close(fd);
    for (int i = 0; i < CROWD; i++) {
        close(silent[i]);
    }
}

int main(int argc, char *argv[])
{
    int status = 0;

    if (argc != 2) {
        return 2;
    }

    pid_t server = fork();

    if (server == 0) {
        execl(argv[1], argv[1], "-p", "47190", "-f", "test-server.conf",
              "-j", "test-server.log", (char *)NULL);
        _exit(127);
    }
    test_conversation();
    test_crowd();
    kill(server, SIGTERM);
    waitpid(server, &status, 0);
    CHECK(WIFEXITED(status));
    CHECK_INT(0, WEXITSTATUS(status));
    unlink("test-server.conf");
    unlink("test-server.log");
    return check_result("server");
}

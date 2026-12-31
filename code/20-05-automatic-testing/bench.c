#include <poll.h>
#include <signal.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

struct board {
    pid_t pid;
    int to;                     /* we write here */
    int from;                   /* we read here */
};

/* Starts a program that behaves like a cable to the board. */
static bool board_connect(struct board *b, char *command[])
{
    int down[2];
    int up[2];

    if (pipe(down) != 0 || pipe(up) != 0) {
        return false;
    }
    b->pid = fork();
    if (b->pid == 0) {
        dup2(down[0], STDIN_FILENO);
        dup2(up[1], STDOUT_FILENO);
        close(down[0]);
        close(down[1]);
        close(up[0]);
        close(up[1]);
        execvp(command[0], command);
        _exit(127);
    }
    close(down[0]);
    close(up[1]);
    b->to = down[1];
    b->from = up[0];
    return b->pid > 0;
}

static void board_disconnect(struct board *b)
{
    kill(b->pid, SIGTERM);
    waitpid(b->pid, NULL, 0);
    close(b->to);
    close(b->from);
}

/* Reads one line without the new line. false: too long, silence or the end. */
static bool board_line(struct board *b, char *line, size_t size, int wait_ms)
{
    size_t length = 0;

    while (length + 1 < size) {
        struct pollfd source = {.fd = b->from, .events = POLLIN};
        char c = '\0';

        if (poll(&source, 1, wait_ms) <= 0 || read(b->from, &c, 1) != 1) {
            break;
        }
        if (c == '\n') {
            line[length] = '\0';
            return true;
        }
        line[length] = c;
        length++;
    }
    line[length] = '\0';
    return false;
}

/* Sends a line (or nothing, if send is NULL), and compares the answer. */
static bool ask(struct board *b, const char *send, const char *want)
{
    char got[80];

    if (send != NULL) {
        dprintf(b->to, "%s\n", send);
    }
    if (!board_line(b, got, sizeof got, 2000)) {
        snprintf(got, sizeof got, "no answer");
    }

    bool ok = strcmp(got, want) == 0;

    printf("%-6s %-10s %s\n", ok ? "ok" : "FAILED", send != NULL ? send : "(start)", got);
    return ok;
}

int main(int argc, char *argv[])
{
    static const struct {
        const char *send;
        const char *want;
    } steps[] = {
        {NULL, "ready"}, {"version", "lamp 1.4"}, {"lamp?", "off"},
        {"lamp 1", "ok"}, {"lamp?", "on"}, {"lamp 0", "ok"},
        {"lamp?", "off"}, {"lamp 7", "unknown"},
    };
    struct board b;
    int failed = 0;

    if (argc < 2 || !board_connect(&b, argv + 1)) {
        fprintf(stderr, "usage: bench COMMAND...\n");
        return 2;
    }
    signal(SIGPIPE, SIG_IGN);           /* the board may disappear at any time */
    for (size_t i = 0; i < sizeof steps / sizeof steps[0] && failed == 0; i++) {
        failed += !ask(&b, steps[i].send, steps[i].want);
    }
    board_disconnect(&b);
    printf("%s\n", failed == 0 ? "board is all right" : "STOPPED");
    return failed == 0 ? 0 : 1;
}

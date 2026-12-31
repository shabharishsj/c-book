/* The test bench: talks to the complete device over its serial port. */
#include <poll.h>
#include <signal.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

struct device {
    pid_t pid;
    int to;
    int from;
};

static bool device_on(struct device *d, char *command[])
{
    int down[2];
    int up[2];

    if (pipe(down) != 0 || pipe(up) != 0) {
        return false;
    }
    d->pid = fork();
    if (d->pid == 0) {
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
    d->to = down[1];
    d->from = up[0];
    return d->pid > 0;
}

/* Pulls out the plug, without asking. */
static void device_off(struct device *d)
{
    kill(d->pid, SIGKILL);
    waitpid(d->pid, NULL, 0);
    close(d->to);
    close(d->from);
}

static long now_ms(void)
{
    struct timespec t;

    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec * 1000 + t.tv_nsec / 1000000;
}

/* Reads until a line contains this text. false: not within the limit. */
static bool wait_for(struct device *d, const char *text, int limit_ms)
{
    long end = now_ms() + limit_ms;
    char line[200];
    size_t length = 0;

    for (;;) {
        struct pollfd source = {.fd = d->from, .events = POLLIN};
        long left = end - now_ms();
        char c = '\0';

        if (left <= 0 || poll(&source, 1, (int)left) <= 0 || read(d->from, &c, 1) != 1) {
            return false;
        }
        if (c != '\n' && length + 1 < sizeof line) {
            line[length] = c;
            length++;
            continue;
        }
        line[length] = '\0';
        length = 0;
        if (strstr(line, text) != NULL) {
            return true;
        }
    }
}

struct step {
    const char *name;
    const char *send;           /* NULL: only wait */
    const char *want;
    int limit_ms;
};

/* Returns how many steps have failed: 0 or 1, because then it stops. */
static int run(struct device *d, const struct step *steps, int count)
{
    for (int i = 0; i < count; i++) {
        if (steps[i].send != NULL) {
            dprintf(d->to, "%s\r", steps[i].send);
        }
        if (!wait_for(d, steps[i].want, steps[i].limit_ms)) {
            printf("FAILED: %s (no \"%s\" within %d ms)\n", steps[i].name, steps[i].want,
                   steps[i].limit_ms);
            return 1;
        }
        printf("ok: %s\n", steps[i].name);
    }
    return 0;
}

int main(int argc, char *argv[])
{
    static const struct step before[] = {
        {"it starts", NULL, "THERMOSTAT 15", 3000},
        {"it is the right version", "version", "version bench", 1000},
        {"it is cold, so the burner starts", NULL, "heater burning", 3000},
        {"a new target", "target 21.5", "ok", 1000},
        {"nonsense is refused", "target 99", "not possible", 1000},
        {"the target is stored", NULL, "saved", 8000},
    };
    static const struct step after[] = {
        {"it starts after a power failure", NULL, "THERMOSTAT 15", 3000},
        {"it still knows the target", NULL, "target 21.5", 1000},
    };
    struct device d;
    int failed = 0;

    signal(SIGPIPE, SIG_IGN);
    if (argc < 2 || !device_on(&d, argv + 1)) {
        fprintf(stderr, "usage: bench COMMAND...\n");
        return 2;
    }
    failed = run(&d, before, sizeof before / sizeof before[0]);
    device_off(&d);
    if (failed == 0 && device_on(&d, argv + 1)) {
        failed = run(&d, after, sizeof after / sizeof after[0]);
        device_off(&d);
    }
    printf("%s\n", failed == 0 ? "the device is all right" : "STOPPED");
    return failed == 0 ? 0 : 1;
}

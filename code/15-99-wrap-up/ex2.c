#include <errno.h>
#include <poll.h>
#include <signal.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

enum { MOST = 10, LINE = 60 };

struct job {
    pid_t pid;
    char line[LINE + 1];                /* the first line of the output */
    int length;
    bool line_complete;
    bool too_slow;
};

static int64_t now_ms(void)
{
    struct timespec t;

    clock_gettime(CLOCK_MONOTONIC, &t);
    return (int64_t)t.tv_sec * 1000 + t.tv_nsec / 1000000;
}

/* Starts a command in a group of its own. The reading end, or -1. */
static int start(struct job *j, const char *command)
{
    int ends[2];

    if (pipe(ends) == -1) {
        return -1;
    }
    j->pid = fork();
    if (j->pid == -1) {
        close(ends[0]);
        close(ends[1]);
        return -1;
    }
    if (j->pid == 0) {
        setpgid(0, 0);
        dup2(ends[1], STDOUT_FILENO);
        close(ends[0]);
        close(ends[1]);
        execl("/bin/sh", "sh", "-c", command, (char *)NULL);
        _exit(127);
    }
    setpgid(j->pid, j->pid);            /* in both: nobody knows who is first */
    close(ends[1]);
    return ends[0];
}

/* One read. false: the output has ended. */
static bool collect(struct job *j, int fd)
{
    char data[500];
    ssize_t got = read(fd, data, sizeof data);

    if (got == -1 && errno == EINTR) {
        return true;
    }
    for (ssize_t i = 0; i < got && !j->line_complete; i++) {
        if (data[i] == '\n' || j->length == LINE) {
            j->line_complete = true;
        } else {
            j->line[j->length] = data[i];
            j->length++;
        }
    }
    return got > 0;
}

static void collect_all(struct job jobs[], struct pollfd fds[], int count, int64_t end)
{
    int running = count;

    while (running > 0) {
        int64_t left = end - now_ms();

        if (left <= 0) {
            break;
        }
        if (poll(fds, (nfds_t)count, (int)left) <= 0) {
            continue;                   /* time over or EINTR: look again */
        }
        for (int i = 0; i < count; i++) {
            if (fds[i].revents != 0 && !collect(&jobs[i], fds[i].fd)) {
                close(fds[i].fd);
                fds[i].fd = -1;
                running--;
            }
        }
    }
    for (int i = 0; i < count; i++) {
        if (fds[i].fd != -1) {
            close(fds[i].fd);           /* its output is still open */
        }
    }
}

/* Waits until the end of the time, and then kills the whole group. */
static int finish(struct job *j, int64_t end)
{
    int status = 0;

    while (waitpid(j->pid, &status, WNOHANG) == 0) {
        if (now_ms() < end) {
            usleep(5000);
            continue;
        }
        j->too_slow = true;
        kill(-j->pid, SIGKILL);
        waitpid(j->pid, &status, 0);
        break;
    }
    return status;
}

/* true if everything is fine with this job. */
static bool report(int number, struct job *j, int64_t end)
{
    int status = finish(j, end);

    if (j->too_slow) {
        printf("%d: too slow\n", number);
        return false;
    }
    if (WIFEXITED(status) && WEXITSTATUS(status) == 0) {
        printf("%d: ok %s\n", number, j->line);
        return true;
    }
    printf("%d: failed (%d) %s\n", number,
           WIFEXITED(status) ? WEXITSTATUS(status) : 128 + WTERMSIG(status), j->line);
    return false;
}

int main(int argc, char *argv[])
{
    static struct job jobs[MOST];
    struct pollfd fds[MOST];
    char *rest = NULL;
    long seconds = argc >= 3 ? strtol(argv[1], &rest, 10) : 0;
    int count = argc - 2;
    bool fine = true;

    if (count > MOST || seconds < 1 || seconds > 60 || *rest != '\0') {
        fprintf(stderr, "Usage: ex2 SECONDS COMMAND...\n");
        return 2;
    }

    int64_t end = now_ms() + seconds * 1000;

    for (int i = 0; i < count; i++) {
        fds[i] = (struct pollfd){.fd = start(&jobs[i], argv[i + 2]), .events = POLLIN};
        if (fds[i].fd == -1) {
            perror("ex2");
            return 1;
        }
    }
    collect_all(jobs, fds, count, end);
    for (int i = 0; i < count; i++) {
        fine = report(i + 1, &jobs[i], end) && fine;
    }
    return fine ? 0 : 1;
}

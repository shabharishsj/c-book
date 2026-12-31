#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>

enum { MOST_PROCESSES = 8, LETTERS = 26, SHOWN = 3, MOST_TEXT = 1000000 };

struct shared {
    size_t size;
    long counts[MOST_PROCESSES][LETTERS];
    char text[MOST_TEXT];
};

/* Everything up to the end of the input, at most size bytes. -1: error. */
static ssize_t read_all(int fd, char *buffer, size_t size)
{
    size_t done = 0;

    while (done < size) {
        ssize_t got = read(fd, buffer + done, size - done);

        if (got == 0) {
            break;
        }
        if (got > 0) {
            done += (size_t)got;
        } else if (errno != EINTR) {
            return -1;
        }
    }
    return (ssize_t)done;
}

static void count(struct shared *s, size_t number, size_t processes)
{
    size_t end = s->size * (number + 1) / processes;

    for (size_t i = s->size * number / processes; i < end; i++) {
        char c = s->text[i];

        if (c >= 'a' && c <= 'z') {
            s->counts[number][c - 'a']++;
        } else if (c >= 'A' && c <= 'Z') {
            s->counts[number][c - 'A']++;
        }
    }
}

static void print_most(const struct shared *s)
{
    long total[LETTERS] = {0};

    for (int p = 0; p < MOST_PROCESSES; p++) {
        for (int i = 0; i < LETTERS; i++) {
            total[i] += s->counts[p][i];
        }
    }
    for (int k = 0; k < SHOWN; k++) {
        int best = 0;

        for (int i = 1; i < LETTERS; i++) {
            if (total[i] > total[best]) {
                best = i;
            }
        }
        if (total[best] == 0) {
            return;
        }
        printf("%c %ld\n", 'a' + best, total[best]);
        total[best] = 0;
    }
}

int main(int argc, char *argv[])
{
    int processes = argc == 2 ? atoi(argv[1]) : 0;

    if (processes < 1 || processes > MOST_PROCESSES) {
        fprintf(stderr, "Usage: ex5 P\n");
        return 2;
    }

    struct shared *s = mmap(NULL, sizeof *s, PROT_READ | PROT_WRITE,
                            MAP_SHARED | MAP_ANONYMOUS, -1, 0);

    if (s == MAP_FAILED) {
        perror("ex5");
        return 1;
    }

    ssize_t got = read_all(STDIN_FILENO, s->text, sizeof s->text);

    if (got == -1) {
        perror("ex5");
        return 1;
    }
    s->size = (size_t)got;
    for (int i = 0; i < processes; i++) {
        pid_t child = fork();

        if (child == -1) {
            perror("ex5");
            return 1;
        }
        if (child == 0) {
            count(s, (size_t)i, (size_t)processes);
            _exit(0);
        }
    }
    while (wait(NULL) > 0) {
        /* until all children have ended */
    }
    print_most(s);
    munmap(s, sizeof *s);
    return 0;
}

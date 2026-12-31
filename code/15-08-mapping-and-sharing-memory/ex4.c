#include <errno.h>
#include <fcntl.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

struct statistic {
    int64_t count;
    int64_t sum;
};

static struct statistic *open_statistic(const char *name)
{
    int fd = open(name, O_RDWR | O_CREAT, 0644);

    if (fd == -1) {
        return NULL;
    }

    void *place = MAP_FAILED;

    if (ftruncate(fd, sizeof(struct statistic)) == 0) {
        place = mmap(NULL, sizeof(struct statistic), PROT_READ | PROT_WRITE,
                     MAP_SHARED, fd, 0);
    }
    close(fd);
    return place == MAP_FAILED ? NULL : place;
}

static bool parse(const char *text, long *value)
{
    char *end = NULL;

    if (text == NULL) {
        return false;
    }
    errno = 0;
    *value = strtol(text, &end, 10);
    return end != text && *end == '\0' && errno == 0;
}

static bool execute(struct statistic *s, char *argv[])
{
    for (int i = 1; argv[i] != NULL; i++) {
        long value = 0;

        if (strcmp(argv[i], "reset") == 0) {
            *s = (struct statistic){0};
        } else if (strcmp(argv[i], "show") == 0) {
            printf("%lld values, sum %lld\n", (long long)s->count, (long long)s->sum);
        } else if (strcmp(argv[i], "add") == 0 && parse(argv[i + 1], &value)) {
            s->count++;
            s->sum += value;
            i++;
        } else {
            return false;
        }
    }
    return true;
}

int main(int argc, char *argv[])
{
    (void)argc;

    struct statistic *s = open_statistic("ex4.dat");

    if (s == NULL) {
        perror("ex4.dat");
        return 1;
    }

    bool ok = execute(s, argv);

    munmap(s, sizeof *s);
    if (!ok) {
        fprintf(stderr, "Usage: ex4 [reset] [add N] [show]\n");
        return 2;
    }
    return 0;
}

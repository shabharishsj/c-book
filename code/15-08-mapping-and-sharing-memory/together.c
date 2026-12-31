#include <stdatomic.h>
#include <stdio.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>

enum { CHILDREN = 4, TURNS = 100000 };

struct shared {
    atomic_int safe;
    int normal;
};

int main(void)
{
    struct shared *s = mmap(NULL, sizeof *s, PROT_READ | PROT_WRITE,
                            MAP_SHARED | MAP_ANONYMOUS, -1, 0);

    if (s == MAP_FAILED) {
        perror("mmap");
        return 1;
    }
    for (int i = 0; i < CHILDREN; i++) {
        pid_t child = fork();

        if (child == -1) {
            perror("fork");
            return 1;
        }
        if (child == 0) {
            for (int k = 0; k < TURNS; k++) {
                atomic_fetch_add(&s->safe, 1);
            }
            if (i == 0) {
                s->normal = 7;          /* only one child writes here */
            }
            _exit(0);
        }
    }
    while (wait(NULL) > 0) {
        /* until all children have ended */
    }
    printf("counted %d, normal %d\n", atomic_load(&s->safe), s->normal);
    munmap(s, sizeof *s);
    return 0;
}

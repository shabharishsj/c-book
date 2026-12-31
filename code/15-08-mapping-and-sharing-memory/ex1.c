#include <stdio.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>

int main(void)
{
    int normal = 1;
    int *shared = mmap(NULL, sizeof(int), PROT_READ | PROT_WRITE,
                       MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    int *private = mmap(NULL, sizeof(int), PROT_READ | PROT_WRITE,
                        MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);

    if (shared == MAP_FAILED || private == MAP_FAILED) {
        return 1;
    }
    *shared = 1;
    *private = 1;
    if (fork() == 0) {
        normal++;
        (*shared)++;
        (*private)++;
        _exit(0);
    }
    wait(NULL);
    printf("%d %d %d\n", normal, *shared, *private);
    return 0;
}

#include <stdio.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>

enum { CHILDREN = 4, PART = 1000 };

int main(void)
{
    size_t size = CHILDREN * sizeof(long);
    long *results = mmap(NULL, size, PROT_READ | PROT_WRITE,
                         MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    long total = 0;

    if (results == MAP_FAILED) {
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
            long sum = 0;

            for (int n = i * PART + 1; n <= (i + 1) * PART; n++) {
                sum += n;
            }
            results[i] = sum;
            _exit(0);
        }
    }
    while (wait(NULL) > 0) {
        /* until all children have ended */
    }
    for (int i = 0; i < CHILDREN; i++) {
        total += results[i];
    }
    printf("total %ld\n", total);
    munmap(results, size);
    return 0;
}

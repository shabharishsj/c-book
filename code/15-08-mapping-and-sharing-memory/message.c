#include <semaphore.h>
#include <stdio.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>

struct box {
    sem_t ready;
    char text[50];
};

int main(void)
{
    struct box *b = mmap(NULL, sizeof *b, PROT_READ | PROT_WRITE,
                         MAP_SHARED | MAP_ANONYMOUS, -1, 0);

    if (b == MAP_FAILED || sem_init(&b->ready, 1, 0) == -1) {
        perror("message");
        return 1;
    }

    pid_t child = fork();

    if (child == -1) {
        perror("fork");
        return 1;
    }
    if (child == 0) {
        snprintf(b->text, sizeof b->text, "17 degrees outside");
        sem_post(&b->ready);                    /* first the text, then the sign */
        _exit(0);
    }
    while (sem_wait(&b->ready) == -1) {
        /* interrupted by a signal: again */
    }
    printf("the child says: %s\n", b->text);
    waitpid(child, NULL, 0);
    sem_destroy(&b->ready);
    munmap(b, sizeof *b);
    return 0;
}

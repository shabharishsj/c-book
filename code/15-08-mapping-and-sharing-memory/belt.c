#include <semaphore.h>
#include <stdio.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>

enum { PLACES = 4, LAST = 1000 };

struct belt {
    sem_t free_places;
    sem_t full_places;
    int items[PLACES];
};

static void take_one(sem_t *s)
{
    while (sem_wait(s) == -1) {
        /* EINTR: again */
    }
}

int main(void)
{
    struct belt *b = mmap(NULL, sizeof *b, PROT_READ | PROT_WRITE,
                          MAP_SHARED | MAP_ANONYMOUS, -1, 0);

    if (b == MAP_FAILED || sem_init(&b->free_places, 1, PLACES) == -1
        || sem_init(&b->full_places, 1, 0) == -1) {
        perror("belt");
        return 1;
    }

    pid_t child = fork();

    if (child == -1) {
        perror("fork");
        return 1;
    }
    if (child == 0) {                           /* the producer */
        for (int i = 0; i <= LAST; i++) {
            take_one(&b->free_places);
            b->items[i % PLACES] = i < LAST ? i + 1 : 0;        /* 0: the end */
            sem_post(&b->full_places);
        }
        _exit(0);
    }

    long sum = 0;

    for (int i = 0; ; i++) {                    /* the consumer */
        take_one(&b->full_places);

        int item = b->items[i % PLACES];

        sem_post(&b->free_places);
        if (item == 0) {
            break;
        }
        sum += item;
    }
    waitpid(child, NULL, 0);
    printf("sum %ld\n", sum);
    munmap(b, sizeof *b);
    return 0;
}

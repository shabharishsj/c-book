#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

static long sum_to(long n)
{
    long sum = 0;

    for (long i = 1; i <= n; i++) {
        sum += i;
    }
    return sum;
}

int main(void)
{
    int ends[2];
    long result = 0;

    if (pipe(ends) == -1) {
        perror("pipe");
        return 1;
    }

    pid_t child = fork();

    if (child == -1) {
        perror("fork");
        return 1;
    }
    if (child == 0) {
        long sum = sum_to(100000);

        close(ends[0]);
        _exit(write(ends[1], &sum, sizeof sum) == sizeof sum ? 0 : 1);
    }
    close(ends[1]);
    if (read(ends[0], &result, sizeof result) != sizeof result) {
        fprintf(stderr, "no result\n");
        return 1;
    }
    close(ends[0]);
    waitpid(child, NULL, 0);
    printf("sum %ld\n", result);
    return 0;
}

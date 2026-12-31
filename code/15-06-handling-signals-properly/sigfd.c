#include <signal.h>
#include <stdio.h>
#include <sys/signalfd.h>
#include <unistd.h>

int main(void)
{
    sigset_t wanted;
    struct signalfd_siginfo info;

    sigemptyset(&wanted);
    sigaddset(&wanted, SIGUSR1);
    sigprocmask(SIG_BLOCK, &wanted, NULL);

    int fd = signalfd(-1, &wanted, 0);

    if (fd == -1) {
        perror("signalfd");
        return 1;
    }
    kill(getpid(), SIGUSR1);
    if (read(fd, &info, sizeof info) == sizeof info) {
        printf("signal %u, %s\n", info.ssi_signo,
               info.ssi_pid == (unsigned)getpid() ? "from myself" : "from somebody else");
    }
    close(fd);
    return 0;
}

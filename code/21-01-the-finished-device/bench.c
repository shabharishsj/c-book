/* The test bench for the complete device: bench BOARD.sh FIRMWARE.elf
   It types on the serial port, changes the temperature, and pulls out the plug. */
#include <poll.h>
#include <signal.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

static const char *const memory_file = "bench-memory.bin";
static const char *const monitor_file = "bench-monitor.sock";

static pid_t device;
static int to_device;
static int from_device;
static int monitor = -1;

static long now_ms(void)
{
    struct timespec t;

    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec * 1000 + t.tv_nsec / 1000000;
}

static void pause_ms(long ms)
{
    nanosleep(&(struct timespec){.tv_sec = ms / 1000, .tv_nsec = ms % 1000 * 1000000}, NULL);
}

static bool monitor_connect(void)
{
    struct sockaddr_un address = {.sun_family = AF_UNIX};

    snprintf(address.sun_path, sizeof address.sun_path, "%s", monitor_file);
    for (long end = now_ms() + 3000; now_ms() < end;) {
        monitor = socket(AF_UNIX, SOCK_STREAM, 0);
        if (connect(monitor, (struct sockaddr *)&address, sizeof address) == 0) {
            return true;
        }
        close(monitor);                         /* QEMU is not ready yet */
        pause_ms(20);
    }
    return false;
}

static bool plug_in(const char *board, const char *firmware)
{
    int down[2];
    int up[2];

    unlink(monitor_file);
    if (pipe(down) != 0 || pipe(up) != 0) {
        return false;
    }
    device = fork();
    if (device == 0) {
        dup2(down[0], STDIN_FILENO);
        dup2(up[1], STDOUT_FILENO);
        close(down[0]);
        close(down[1]);
        close(up[0]);
        close(up[1]);
        execlp("bash", "bash", board, firmware, memory_file, monitor_file, (char *)NULL);
        _exit(127);
    }
    close(down[0]);
    close(up[1]);
    to_device = down[1];
    from_device = up[0];
    return device > 0 && monitor_connect();
}

static void pull_out(void)
{
    kill(device, SIGKILL);
    waitpid(device, NULL, 0);
    close(to_device);
    close(from_device);
    close(monitor);
}

/* Reads until a line contains this text. */
static bool wait_for(const char *text, int limit_ms)
{
    long end = now_ms() + limit_ms;
    char line[200];
    size_t length = 0;

    for (;;) {
        struct pollfd source = {.fd = from_device, .events = POLLIN};
        long left = end - now_ms();
        char c = '\0';

        if (left <= 0 || poll(&source, 1, (int)left) <= 0 || read(from_device, &c, 1) != 1) {
            return false;
        }
        if (c != '\n' && length + 1 < sizeof line) {
            line[length] = c;
            length++;
            continue;
        }
        line[length] = '\0';
        length = 0;
        if (strstr(line, text) != NULL) {
            return true;
        }
    }
}

/* One step. type and tenths are optional: NULL, and -1. */
static bool step(const char *name, const char *type, int tenths, const char *want, int limit_ms)
{
    long start = now_ms();
    bool ok;

    if (tenths >= 0) {
        dprintf(monitor, "qom-set /machine/peripheral/thermometer temperature %d\n",
                tenths * 100);
    }
    if (type != NULL) {
        dprintf(to_device, "%s\r", type);
    }
    ok = wait_for(want, limit_ms);
    printf("%s: %s\n", ok ? "ok" : "FAILED", name);
    if (!ok) {
        printf("no \"%s\" within %ld ms\n", want, now_ms() - start);
    }
    return ok;
}

static bool before_power_failure(void)
{
    if (!step("it starts", NULL, 50, "FRIDGE GUARD 1.0", 3000)) {
        return false;
    }
    pause_ms(300);                              /* until it has measured the 5 degrees */
    return step("it measures", "status", -1, "now 5.0", 1000)
        && step("too warm", NULL, 95, "waiting", 1000)
        && step("the alarm comes", NULL, -1, "ALARM", 4000)
        && step("somebody comes", "ack", -1, "quiet", 1000)
        && step("the door is closed", NULL, 60, "ok", 1000)
        && step("nonsense is refused", "max 99", -1, "refused", 1000)
        && step("a new limit", "max 10.5", -1, "stored", 1000);
}

static bool after_power_failure(void)
{
    return step("it starts again", NULL, 95, "FRIDGE GUARD 1.0", 3000)
        && step("it knows the limit", "status", -1, "to 10.5", 1000)
        && step("the program hangs, the watchdog helps", "hang", -1, "by the watchdog", 3000)
        && step("and it still knows the limit", "status", -1, "to 10.5", 1000);
}

int main(int argc, char *argv[])
{
    bool ok = false;

    signal(SIGPIPE, SIG_IGN);
    if (argc != 3) {
        fprintf(stderr, "usage: bench BOARD.sh FIRMWARE.elf\n");
        return 2;
    }
    unlink(memory_file);                        /* a new device */
    if (plug_in(argv[1], argv[2])) {
        ok = before_power_failure();
        pull_out();
        if (ok) {
            ok = plug_in(argv[1], argv[2]) && after_power_failure();
            pull_out();
        }
    }
    unlink(memory_file);
    unlink(monitor_file);
    printf("%s\n", ok ? "THE DEVICE IS ALL RIGHT" : "STOPPED");
    return ok ? 0 : 1;
}

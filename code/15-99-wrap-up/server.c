#include <errno.h>
#include <poll.h>
#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/signalfd.h>
#include <sys/socket.h>
#include <sys/timerfd.h>
#include <unistd.h>
#include "log.h"
#include "net.h"
#include "server.h"
#include "storage.h"

enum { DOOR, SIGNALS, CLOCK, FIRST_VISITOR };       /* places in fds */
enum { MOST_VISITORS = 20, PLACES = FIRST_VISITOR + MOST_VISITORS, LINE = 80 };

struct visitor {
    unsigned long last_heard;           /* the number of the last line */
    size_t length;
    char line[LINE + 1];
};

/* Place i of fds and place i of visitors belong together. */
struct server {
    struct session *session;
    struct pollfd fds[PLACES];
    struct visitor visitors[PLACES];
    int count;                          /* so many places are in use */
    unsigned long lines;                /* counts all lines and visitors */
    bool stop;
};

/* Sends an answer without ever waiting. false: the visitor must go. */
__attribute__((format(printf, 3, 4)))
static bool reply(const struct server *v, int i, const char *format, ...)
{
    char text[LINE * 2];
    va_list args;

    va_start(args, format);
    int size = vsnprintf(text, sizeof text, format, args);
    va_end(args);
    if (size < 0 || (size_t)size >= sizeof text) {
        return false;
    }
    return send(v->fds[i].fd, text, (size_t)size, MSG_NOSIGNAL | MSG_DONTWAIT) == size;
}

/* ---- the commands of the visitors ---- */

static bool save(const struct server *v)
{
    const struct settings *now = &v->session->thermostat->settings;

    if (!storage_save(v->session->settings_file, now)) {
        log_error("%s not saved: %s", v->session->settings_file, strerror(errno));
        return false;
    }
    log_info("settings saved: target %d, mode %s", now->target, mode_name(now->mode));
    return true;
}

static bool run_status(struct server *v, int i, const char *argument)
{
    const struct thermostat *t = v->session->thermostat;

    (void)argument;
    return reply(v, i, "room %d.%d, target %d.%d, heating %s, mode %s\n",
                 t->room / 10, t->room % 10, t->settings.target / 10,
                 t->settings.target % 10, t->heating ? "on" : "off",
                 mode_name(t->settings.mode));
}

static bool run_target(struct server *v, int i, const char *argument)
{
    struct thermostat *t = v->session->thermostat;
    char *end = NULL;
    double wish = strtod(argument, &end);

    if (end == argument || *end != '\0' || !settings_set_target(&t->settings, wish)) {
        return reply(v, i, "not possible\n");
    }
    recorder_add(&v->session->recorder, t->elapsed, "target %d.%d",
                 t->settings.target / 10, t->settings.target % 10);
    return reply(v, i, save(v) ? "ok\n" : "ok, but not saved\n");
}

static bool run_mode(struct server *v, int i, const char *argument)
{
    struct thermostat *t = v->session->thermostat;

    for (int m = 0; m < MODE_COUNT; m++) {
        if (strcmp(argument, mode_name((enum mode)m)) == 0) {
            t->settings.mode = (enum mode)m;
            recorder_add(&v->session->recorder, t->elapsed, "mode %s", argument);
            return reply(v, i, save(v) ? "ok\n" : "ok, but not saved\n");
        }
    }
    return reply(v, i, "not possible\n");
}

static bool run_recent(struct server *v, int i, const char *argument)
{
    const struct recorder *r = &v->session->recorder;

    (void)argument;
    for (int k = 0; k < recorder_count(r); k++) {
        const struct note *n = recorder_get(r, k);

        if (!reply(v, i, "minute %d: %s\n", n->minute, n->text)) {
            return false;
        }
    }
    return reply(v, i, "end\n");
}

static bool run_bye(struct server *v, int i, const char *argument)
{
    (void)argument;
    reply(v, i, "bye\n");
    return false;
}

static const struct {
    const char *name;
    bool (*run)(struct server *v, int i, const char *argument);
} commands[] = {
    {"status", run_status}, {"target", run_target}, {"mode", run_mode},
    {"recent", run_recent}, {"bye", run_bye}
};

/* false: the visitor goes. */
static bool execute(struct server *v, int i, char *line)
{
    char *argument = strchr(line, ' ');

    if (argument != NULL) {
        *argument = '\0';
        argument++;
    } else {
        argument = line + strlen(line);         /* an empty text */
    }
    for (size_t k = 0; k < sizeof commands / sizeof commands[0]; k++) {
        if (strcmp(line, commands[k].name) == 0) {
            return commands[k].run(v, i, argument);
        }
    }
    return reply(v, i, "status, target N, mode auto|frost|off, recent, bye\n");
}

/* ---- the four sources of events ---- */

static void remove_visitor(struct server *v, int i)
{
    close(v->fds[i].fd);
    v->count--;
    v->fds[i] = v->fds[v->count];
    v->visitors[i] = v->visitors[v->count];
}

/* Whoever has been silent for the longest time makes room. */
static void make_room(struct server *v)
{
    int silent = FIRST_VISITOR;

    for (int i = FIRST_VISITOR + 1; i < v->count; i++) {
        if (v->visitors[i].last_heard < v->visitors[silent].last_heard) {
            silent = i;
        }
    }
    log_warn("too many visitors");
    remove_visitor(v, silent);
}

static void open_door(struct server *v)
{
    int fd = accept(v->fds[DOOR].fd, NULL, NULL);

    if (fd == -1) {
        return;
    }
    if (v->count == PLACES) {
        make_room(v);
    }
    v->lines++;
    v->fds[v->count] = (struct pollfd){.fd = fd, .events = POLLIN};
    v->visitors[v->count] = (struct visitor){.last_heard = v->lines};
    v->count++;
}

/* One read. false: the visitor goes. */
static bool listen_to(struct server *v, int i)
{
    struct visitor *who = &v->visitors[i];
    char data[LINE];
    ssize_t got = read(v->fds[i].fd, data, sizeof data);

    if (got <= 0) {
        return got == -1 && errno == EINTR;
    }
    for (ssize_t k = 0; k < got; k++) {
        if (data[k] == '\n') {
            who->line[who->length] = '\0';
            who->length = 0;
            v->lines++;
            who->last_heard = v->lines;
            if (!execute(v, i, who->line)) {
                return false;
            }
        } else if (who->length == LINE) {
            return false;                       /* too long */
        } else {
            who->line[who->length] = data[k];
            who->length++;
        }
    }
    return true;
}

static void look_at_clock(struct server *v)
{
    uint64_t minutes = 0;

    if (read(v->fds[CLOCK].fd, &minutes, sizeof minutes) != sizeof minutes) {
        return;
    }
    for (; minutes > 0; minutes--) {            /* more than one if we were late */
        thermostat_tick(v->session->thermostat);
        commands_handle_events(v->session);
    }
}

static void deal_with_signal(struct server *v)
{
    struct signalfd_siginfo info;

    if (read(v->fds[SIGNALS].fd, &info, sizeof info) != sizeof info) {
        return;
    }
    if (info.ssi_signo == SIGHUP) {
        storage_load(v->session->settings_file, &v->session->thermostat->settings);
        log_info("settings read again");
    } else {
        v->stop = true;
    }
}

/* ---- beginning and end ---- */

static bool begin(struct server *v, uint16_t port, int minute_ms)
{
    struct timespec minute = {
        .tv_sec = minute_ms / 1000, .tv_nsec = minute_ms % 1000 * 1000000L
    };
    struct itimerspec every = {.it_value = minute, .it_interval = minute};
    sigset_t wanted;

    sigemptyset(&wanted);
    sigaddset(&wanted, SIGTERM);
    sigaddset(&wanted, SIGINT);
    sigaddset(&wanted, SIGHUP);
    if (sigprocmask(SIG_BLOCK, &wanted, NULL) == -1) {
        return false;
    }
    v->fds[DOOR].fd = tcp_listen(port, false);
    v->fds[SIGNALS].fd = signalfd(-1, &wanted, SFD_CLOEXEC);
    v->fds[CLOCK].fd = timerfd_create(CLOCK_MONOTONIC, TFD_CLOEXEC);
    v->count = FIRST_VISITOR;
    for (int i = 0; i < FIRST_VISITOR; i++) {
        if (v->fds[i].fd == -1) {
            return false;
        }
        v->fds[i].events = POLLIN;
    }
    return timerfd_settime(v->fds[CLOCK].fd, 0, &every, NULL) == 0;
}

bool server_run(struct session *s, uint16_t port, int minute_ms)
{
    static struct server v;

    v = (struct server){.session = s};
    if (!begin(&v, port, minute_ms)) {
        return false;
    }
    log_info("waiting for visitors on port %d", port);
    while (!v.stop) {
        if (poll(v.fds, (nfds_t)v.count, -1) == -1) {
            continue;                           /* EINTR */
        }
        for (int i = v.count - 1; i >= FIRST_VISITOR; i--) {
            if (v.fds[i].revents != 0 && !listen_to(&v, i)) {
                remove_visitor(&v, i);
            }
        }
        if (v.fds[CLOCK].revents != 0) {
            look_at_clock(&v);
        }
        if (v.fds[SIGNALS].revents != 0) {
            deal_with_signal(&v);
        }
        if (v.fds[DOOR].revents != 0) {
            open_door(&v);
        }
    }
    while (v.count > 0) {
        v.count--;
        close(v.fds[v.count].fd);
    }
    save(&v);
    return true;
}

#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>

/* Thermostat, version 4. All temperatures are in tenths of a degree. */
enum {
    START_ROOM = 180,
    START_TARGET = 200,
    FROST_TARGET = 80,
    HYSTERESIS = 5,       /* this much above and below the target */
    WARMING = 2,          /* per minute, with the heating on */
    COOLING = 1,          /* per minute, with the heating off */
    COLDEST = 50,         /* the room never gets colder */
    MAX_MINUTES = 600,
    INTERVAL = 10,        /* one reading every 10 minutes */
    HISTORY = 12,         /* so many readings are kept: 2 hours */
    WORD = 10             /* room for a command */
};

/* ---- types ---- */

enum mode { MODE_AUTO, MODE_FROST, MODE_OFF, MODE_COUNT };

/* What can happen in one minute. Several are possible at the same time. */
enum event {
    EVENT_SWITCHED = 1u << 0,
    EVENT_STORED = 1u << 1
};

/* A ring: the last HISTORY readings. */
struct history {
    int readings[HISTORY];
    int stored;                 /* all since the start, also the overwritten ones */
};

struct thermostat {
    int room;
    int target;
    int minutes_on;
    int elapsed;                /* minutes since the start */
    enum mode mode;
    bool heating;
    struct history history;
};

struct command {
    const char *name;
    const char *help;
    bool (*run)(struct thermostat *t);      /* false: end the program */
};

/* ---- decisions: no input, no output ---- */

/* Should the heating be on now? Between the limits, nothing changes. */
static bool decide(int room, int target, bool heating)
{
    if (room < target - HYSTERESIS) {
        return true;
    }
    if (room > target + HYSTERESIS) {
        return false;
    }
    return heating;
}

/* The temperature of the room one minute later. */
static int next_room(int room, bool heating)
{
    int next = heating ? room + WARMING : room - COOLING;

    return next < COLDEST ? COLDEST : next;
}

/* degrees must be from 0 to 100. The caller has checked it. */
static int to_tenths(double degrees)
{
    assert(degrees >= 0.0 && degrees <= 100.0);
    return (int)(degrees * 10.0 + 0.5);
}

/* ---- the history ---- */

static void history_add(struct history *h, int value)
{
    h->readings[h->stored % HISTORY] = value;
    h->stored++;
}

static int history_count(const struct history *h)
{
    return h->stored < HISTORY ? h->stored : HISTORY;
}

/* i = 0 is the oldest reading that is still there. */
static int history_get(const struct history *h, int i)
{
    assert(i >= 0 && i < history_count(h));
    return h->readings[(h->stored - history_count(h) + i) % HISTORY];
}

struct summary {
    int lowest;
    int highest;
    int average;
};

static struct summary history_summary(const struct history *h)
{
    int count = history_count(h);
    int total = 0;
    struct summary s = {0};

    assert(count > 0);
    s.lowest = s.highest = history_get(h, 0);
    for (int i = 0; i < count; i++) {
        int value = history_get(h, i);

        s.lowest = value < s.lowest ? value : s.lowest;
        s.highest = value > s.highest ? value : s.highest;
        total += value;
    }
    s.average = (total + count / 2) / count;
    return s;
}

/* ---- the device ---- */

static bool wants_heat(const struct thermostat *t)
{
    switch (t->mode) {
    case MODE_AUTO:
        return decide(t->room, t->target, t->heating);
    case MODE_FROST:
        return decide(t->room, FROST_TARGET, t->heating);
    case MODE_OFF:
    case MODE_COUNT:
        return false;
    }
    return false;
}

/* Lets one minute pass. Hands back what has happened, as EVENT_ flags. */
static unsigned int thermostat_tick(struct thermostat *t)
{
    unsigned int events = 0;
    bool wanted = wants_heat(t);

    if (wanted != t->heating) {
        t->heating = wanted;
        events |= EVENT_SWITCHED;
    }
    if (t->heating) {
        t->minutes_on++;
    }
    t->room = next_room(t->room, t->heating);
    t->elapsed++;
    if (t->elapsed % INTERVAL == 0) {
        history_add(&t->history, t->room);
        events |= EVENT_STORED;
    }
    return events;
}

/* ---- texts ---- */

/* Is start the beginning of text? An empty start does not count. */
static bool shortens(const char *start, const char *text)
{
    if (*start == '\0') {
        return false;
    }
    while (*start != '\0') {
        if (*start != *text) {
            return false;
        }
        start++;
        text++;
    }
    return true;
}

static const char *const mode_names[MODE_COUNT] = {
    [MODE_AUTO] = "auto",
    [MODE_FROST] = "frost",
    [MODE_OFF] = "off"
};

static bool parse_mode(const char *word, enum mode *mode)
{
    for (int i = 0; i < MODE_COUNT; i++) {
        if (shortens(word, mode_names[i])) {
            *mode = (enum mode)i;
            return true;
        }
    }
    return false;
}

/* ---- output ---- */

static void print_tenths(const char *label, int tenths)
{
    printf("%s%d.%d", label, tenths / 10, tenths % 10);
}

static void print_status(const struct thermostat *t)
{
    print_tenths("Room ", t->room);
    print_tenths(", target ", t->target);
    printf(", heating %s, %d min in total, mode %s\n",
           t->heating ? "on" : "off", t->minutes_on, mode_names[t->mode]);
}

static void print_history(const struct history *h, int elapsed)
{
    int count = history_count(h);

    for (int i = 0; i < count; i++) {
        int number = h->stored - count + i;         /* counted from the start */
        int value = history_get(h, i);

        printf("%4d min ago ", elapsed - (number + 1) * INTERVAL);
        print_tenths("", value);
        printf(" ");
        for (int k = 0; k < value / 10; k++) {
            printf("#");
        }
        printf("\n");
    }

    struct summary s = history_summary(h);

    print_tenths("lowest ", s.lowest);
    print_tenths(", highest ", s.highest);
    print_tenths(", average ", s.average);
    printf("\n");
}

/* ---- the commands: each gets the thermostat ---- */

static bool run_help(struct thermostat *t);

static bool run_status(struct thermostat *t)
{
    print_status(t);
    return true;
}

static bool run_target(struct thermostat *t)
{
    double wish = 0.0;

    printf("Target (5-30): ");
    if (scanf("%lf", &wish) == 1 && wish >= 5.0 && wish <= 30.0) {
        t->target = to_tenths(wish);
    } else {
        printf("Not possible.\n");
    }
    return true;
}

static bool run_mode(struct thermostat *t)
{
    char word[WORD] = "";

    printf("Mode (auto, frost, off): ");
    if (scanf("%9s", word) != 1 || !parse_mode(word, &t->mode)) {
        printf("Not possible.\n");
    }
    return true;
}

static bool run_wait(struct thermostat *t)
{
    int minutes = 0;

    printf("Minutes (1-%d): ", MAX_MINUTES);
    if (scanf("%d", &minutes) != 1 || minutes < 1 || minutes > MAX_MINUTES) {
        printf("Not possible.\n");
        return true;
    }
    for (int minute = 1; minute <= minutes; minute++) {
        int before = t->room;

        if (thermostat_tick(t) & EVENT_SWITCHED) {
            printf("minute %d: heating %s", minute, t->heating ? "on" : "off");
            print_tenths(" at ", before);
            printf("\n");
        }
    }
    print_status(t);
    return true;
}

static bool run_history(struct thermostat *t)
{
    if (history_count(&t->history) == 0) {
        printf("No readings yet.\n");
    } else {
        print_history(&t->history, t->elapsed);
    }
    return true;
}

static bool run_quit(struct thermostat *t)
{
    (void)t;
    return false;
}

static const struct command commands[] = {
    {"status", "show the room and the heating", run_status},
    {"target", "choose the temperature", run_target},
    {"mode", "auto, frost or off", run_mode},
    {"wait", "let some minutes pass", run_wait},
    {"history", "show the last two hours", run_history},
    {"help", "show this list", run_help},
    {"quit", "end the program", run_quit}
};

enum { COMMANDS = sizeof commands / sizeof commands[0] };

static bool run_help(struct thermostat *t)
{
    (void)t;
    for (int i = 0; i < COMMANDS; i++) {
        printf("%-8s %s\n", commands[i].name, commands[i].help);
    }
    return true;
}

/* NULL if there is no such command. */
static const struct command *find_command(const char *word)
{
    for (int i = 0; i < COMMANDS; i++) {
        if (shortens(word, commands[i].name)) {
            return &commands[i];
        }
    }
    return NULL;
}

/* ---- tests ---- */

static void test_decisions(void)
{
    /* too cold, too warm */
    assert(decide(194, 200, false));
    assert(decide(194, 200, true));
    assert(!decide(206, 200, true));
    assert(!decide(206, 200, false));
    /* exactly at the limits and between them: as before */
    assert(!decide(195, 200, false));
    assert(decide(195, 200, true));
    assert(decide(205, 200, true));
    assert(!decide(205, 200, false));

    assert(next_room(180, true) == 182);
    assert(next_room(180, false) == 179);
    assert(next_room(50, false) == 50);

    assert(to_tenths(20.0) == 200);
    assert(to_tenths(25.5) == 255);
}

static void test_history(void)
{
    struct history h = {0};

    assert(history_count(&h) == 0);
    for (int i = 0; i < HISTORY; i++) {
        history_add(&h, 100 + i);
    }
    assert(history_count(&h) == HISTORY && history_get(&h, 0) == 100);

    /* one more: the oldest reading is overwritten */
    history_add(&h, 500);
    assert(history_count(&h) == HISTORY);
    assert(history_get(&h, 0) == 101 && history_get(&h, HISTORY - 1) == 500);

    struct summary s = history_summary(&h);

    assert(s.lowest == 101 && s.highest == 500);
}

static void test_device(void)
{
    struct thermostat t = {.room = START_ROOM, .target = START_TARGET};

    assert(thermostat_tick(&t) == EVENT_SWITCHED);
    assert(t.heating && t.room == START_ROOM + WARMING && t.minutes_on == 1);
    for (int i = 2; i < INTERVAL; i++) {
        assert(thermostat_tick(&t) == 0);
    }
    assert(thermostat_tick(&t) & EVENT_STORED);
    assert(t.history.stored == 1);

    /* a thousand minutes: never far from the target */
    for (int i = 0; i < 1000; i++) {
        thermostat_tick(&t);
        assert(t.room >= START_ROOM && t.room <= START_TARGET + HYSTERESIS + WARMING);
    }

    t.mode = MODE_FROST;
    for (int i = 0; i < 1000; i++) {
        thermostat_tick(&t);
        assert(t.room >= FROST_TARGET - HYSTERESIS - WARMING);
    }
    assert(t.room < 90 && t.target == START_TARGET);

    t.mode = MODE_OFF;
    for (int i = 0; i < 1000; i++) {
        thermostat_tick(&t);
    }
    assert(t.room == COLDEST && !t.heating);
}

static void test_words(void)
{
    enum mode mode = MODE_AUTO;

    assert(find_command("s")->run == run_status);
    assert(find_command("hist")->run == run_history);
    assert(find_command("he")->run == run_help);
    assert(find_command("historyx") == NULL);
    assert(find_command("") == NULL);
    assert(parse_mode("fr", &mode) && mode == MODE_FROST);
    assert(!parse_mode("hot", &mode) && mode == MODE_FROST);
}

/* ---- the menu ---- */

static void skip_line(void)
{
    int c = getchar();

    while (c != '\n' && c != EOF) {
        c = getchar();
    }
}

int main(void)
{
    struct thermostat t = {.room = START_ROOM, .target = START_TARGET};
    char word[WORD] = "";
    bool running = true;

    test_decisions();
    test_history();
    test_device();
    test_words();

    printf("THERMOSTAT 4\nType help for a list of commands.\n");
    while (running) {
        printf("> ");
        if (scanf("%9s", word) != 1) {
            break;
        }

        const struct command *command = find_command(word);

        if (command != NULL) {
            running = command->run(&t);
        } else {
            printf("Unknown command.\n");
        }
        skip_line();
    }
    printf("Goodbye.\n");
    return 0;
}

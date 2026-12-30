#include <assert.h>
#include <stdbool.h>
#include <stdio.h>

/* Thermostat, version 3. All temperatures are in tenths of a degree. */
enum {
    START_ROOM = 180,
    START_TARGET = 200,
    HYSTERESIS = 5,       /* this much above and below the target */
    WARMING = 2,          /* per minute, with the heating on */
    COOLING = 1,          /* per minute, with the heating off */
    COLDEST = 50,         /* the room never gets colder */
    MAX_MINUTES = 600,
    INTERVAL = 10,        /* one reading every 10 minutes */
    HISTORY = 12,         /* so many readings are kept: 2 hours */
    WORD = 10             /* room for a command */
};

enum { STATUS, TARGET, WAIT, SHOW_HISTORY, QUIT, COMMANDS, UNKNOWN = -1 };

/* ---- decisions: no input, no output ---- */

/* Should the heating be on now? Between the limits, nothing changes. */
bool decide(int room, int target, bool heating)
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
int next_room(int room, bool heating)
{
    int next = heating ? room + WARMING : room - COOLING;

    return next < COLDEST ? COLDEST : next;
}

/* degrees must be from 0 to 100. The caller has checked it. */
int to_tenths(double degrees)
{
    assert(degrees >= 0.0 && degrees <= 100.0);
    return (int)(degrees * 10.0 + 0.5);
}

/* ---- texts ---- */

/* Is start the beginning of text? */
bool starts_with(const char text[], const char start[])
{
    for (size_t i = 0; start[i] != '\0'; i++) {
        if (text[i] != start[i]) {
            return false;
        }
    }
    return true;
}

/* Hands back STATUS, TARGET and so on, or UNKNOWN. A command may be shortened. */
int find_command(const char word[])
{
    static const char names[COMMANDS][WORD] = {
        [STATUS] = "status",
        [TARGET] = "target",
        [WAIT] = "wait",
        [SHOW_HISTORY] = "history",
        [QUIT] = "quit"
    };

    for (int i = 0; i < COMMANDS; i++) {
        if (word[0] != '\0' && starts_with(names[i], word)) {
            return i;
        }
    }
    return UNKNOWN;
}

/* ---- the history: a ring of HISTORY places ----
   stored counts all readings since the start, also the overwritten ones. */

void store(int history[], int stored, int value)
{
    history[stored % HISTORY] = value;
}

int available(int stored)
{
    return stored < HISTORY ? stored : HISTORY;
}

/* Copies the readings into list, the oldest one first. Hands back how many. */
int copy_in_order(int list[], const int history[], int stored)
{
    int count = available(stored);
    int oldest = stored - count;

    for (int i = 0; i < count; i++) {
        list[i] = history[(oldest + i) % HISTORY];
    }
    return count;
}

int smallest(const int list[], int count)
{
    int best = list[0];

    assert(count > 0);
    for (int i = 1; i < count; i++) {
        best = list[i] < best ? list[i] : best;
    }
    return best;
}

int largest(const int list[], int count)
{
    int best = list[0];

    assert(count > 0);
    for (int i = 1; i < count; i++) {
        best = list[i] > best ? list[i] : best;
    }
    return best;
}

int average(const int list[], int count)
{
    int total = 0;

    assert(count > 0);
    for (int i = 0; i < count; i++) {
        total += list[i];
    }
    return (total + count / 2) / count;
}

void test_history(void)
{
    int history[HISTORY] = {0};
    int list[HISTORY] = {0};

    assert(copy_in_order(list, history, 0) == 0);

    for (int i = 0; i < HISTORY; i++) {
        store(history, i, 100 + i);
    }
    assert(copy_in_order(list, history, HISTORY) == HISTORY);
    assert(list[0] == 100);

    /* one more: the oldest reading is overwritten */
    store(history, HISTORY, 500);
    assert(copy_in_order(list, history, HISTORY + 1) == HISTORY);
    assert(list[0] == 101);
    assert(list[HISTORY - 1] == 500);

    assert(smallest(list, HISTORY) == 101);
    assert(largest(list, HISTORY) == 500);
    assert(average(list, 2) == 102);
}

void run_tests(void)
{
    assert(find_command("status") == STATUS);
    assert(find_command("s") == STATUS);
    assert(find_command("hist") == SHOW_HISTORY);
    assert(find_command("historyx") == UNKNOWN);
    assert(find_command("x") == UNKNOWN);
    assert(find_command("") == UNKNOWN);
    test_history();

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
    assert(to_tenths(0.0) == 0);
}

/* ---- input and output ---- */

void print_tenths(int tenths)
{
    printf("%d.%d", tenths / 10, tenths % 10);
}

void print_status(int room, int target, bool heating, int minutes_on)
{
    printf("Room ");
    print_tenths(room);
    printf(", target ");
    print_tenths(target);
    printf(", heating %s, %d min in total\n", heating ? "on" : "off", minutes_on);
}

void print_switched(int minute, bool heating, int room)
{
    printf("minute %d: heating %s at ", minute, heating ? "on" : "off");
    print_tenths(room);
    printf("\n");
}

void print_history(const int history[], int stored, int elapsed)
{
    int list[HISTORY] = {0};
    int count = copy_in_order(list, history, stored);

    if (count == 0) {
        printf("No readings yet.\n");
        return;
    }

    for (int i = 0; i < count; i++) {
        int number = stored - count + i;          /* counted from the start */
        int taken_at = (number + 1) * INTERVAL;

        printf("%4d min ago ", elapsed - taken_at);
        print_tenths(list[i]);
        printf(" ");
        for (int k = 0; k < list[i] / 10; k++) {
            printf("#");
        }
        printf("\n");
    }

    printf("lowest ");
    print_tenths(smallest(list, count));
    printf(", highest ");
    print_tenths(largest(list, count));
    printf(", average ");
    print_tenths(average(list, count));
    printf("\n");
}

/* Hands back the new target, or the old one if the input is not possible. */
int read_target(int old)
{
    double wish = 0.0;

    printf("Target (5-30): ");
    if (scanf("%lf", &wish) == 1 && wish >= 5.0 && wish <= 30.0) {
        return to_tenths(wish);
    }
    printf("Not possible.\n");
    return old;
}

/* Hands back 0 if the input is not possible. */
int read_minutes(void)
{
    int minutes = 0;

    printf("Minutes (1-%d): ", MAX_MINUTES);
    if (scanf("%d", &minutes) == 1 && minutes >= 1 && minutes <= MAX_MINUTES) {
        return minutes;
    }
    printf("Not possible.\n");
    return 0;
}

void skip_line(void)
{
    int c = getchar();

    while (c != '\n' && c != EOF) {
        c = getchar();
    }
}

/* ---- the menu ---- */

int main(void)
{
    int room = START_ROOM;
    int target = START_TARGET;
    int minutes_on = 0;
    int history[HISTORY] = {0};
    int stored = 0;
    int elapsed = 0;
    bool heating = false;
    bool running = true;

    run_tests();

    printf("THERMOSTAT 3\n");
    printf("Commands: status, target, wait, history, quit\n");

    while (running) {
        char word[WORD] = "";

        printf("> ");
        if (scanf("%9s", word) != 1) {
            break;
        }

        switch (find_command(word)) {
        case STATUS:
            print_status(room, target, heating, minutes_on);
            break;

        case TARGET:
            target = read_target(target);
            break;

        case WAIT: {
            int minutes = read_minutes();

            for (int minute = 1; minute <= minutes; minute++) {
                bool wanted = decide(room, target, heating);

                if (wanted != heating) {
                    print_switched(minute, wanted, room);
                }
                heating = wanted;
                minutes_on += heating ? 1 : 0;
                room = next_room(room, heating);
                elapsed++;
                if (elapsed % INTERVAL == 0) {
                    store(history, stored, room);
                    stored++;
                }
            }
            if (minutes > 0) {
                print_status(room, target, heating, minutes_on);
            }
            break;
        }

        case SHOW_HISTORY:
            print_history(history, stored, elapsed);
            break;

        case QUIT:
            running = false;
            break;

        default:
            printf("Unknown command.\n");
            break;
        }

        skip_line();
    }

    printf("Goodbye.\n");
    return 0;
}

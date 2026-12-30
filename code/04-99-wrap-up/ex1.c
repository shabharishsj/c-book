#include <assert.h>
#include <stdbool.h>
#include <stdio.h>

/* Thermostat, version 2. All temperatures are in tenths of a degree. */
enum {
    START_ROOM = 180,
    START_TARGET = 200,
    HYSTERESIS = 5,       /* this much above and below the target */
    WARMING = 2,          /* per minute, with the heating on */
    COOLING = 1,          /* per minute, with the heating off */
    COLDEST = 50,         /* the room never gets colder */
    MAX_MINUTES = 600
};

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

void run_tests(void)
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
    bool heating = false;
    bool running = true;

    run_tests();

    printf("THERMOSTAT 2\n");
    printf("s = status, t = target, w = wait, q = quit\n");

    while (running) {
        char command = '?';

        printf("> ");
        if (scanf(" %c", &command) != 1) {
            break;
        }

        switch (command) {
        case 's':
            print_status(room, target, heating, minutes_on);
            break;

        case 't':
            target = read_target(target);
            break;

        case 'w': {
            int minutes = read_minutes();

            for (int minute = 1; minute <= minutes; minute++) {
                bool wanted = decide(room, target, heating);

                if (wanted != heating) {
                    print_switched(minute, wanted, room);
                }
                heating = wanted;
                minutes_on += heating ? 1 : 0;
                room = next_room(room, heating);
            }
            if (minutes > 0) {
                print_status(room, target, heating, minutes_on);
            }
            break;
        }

        case 'q':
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

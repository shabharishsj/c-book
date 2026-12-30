#include <stdbool.h>
#include <stdio.h>

/* Thermostat, version 1. All temperatures are in tenths of a degree. */
int main(void)
{
    int room = 180;
    int target = 200;
    bool heating = false;
    bool running = true;

    printf("THERMOSTAT 1\n");
    printf("s = status, t = target, w = wait, q = quit\n");

    while (running) {
        char command = '?';

        printf("> ");
        if (scanf(" %c", &command) != 1) {
            break;
        }

        switch (command) {
        case 's':
            printf("Room %d.%d, target %d.%d, heating %s\n", room / 10, room % 10,
                   target / 10, target % 10, heating ? "on" : "off");
            break;

        case 't': {
            double wish = 0.0;

            printf("Target (5-30): ");
            if (scanf("%lf", &wish) == 1 && wish >= 5.0 && wish <= 30.0) {
                target = (int)(wish * 10 + 0.5);
            } else {
                printf("Not possible.\n");
            }
            break;
        }

        case 'w': {
            int minutes = 0;

            printf("Minutes (1-600): ");
            if (scanf("%d", &minutes) != 1 || minutes < 1 || minutes > 600) {
                printf("Not possible.\n");
                break;
            }
            for (int minute = 1; minute <= minutes; minute++) {
                if (room < target - 5 && !heating) {
                    heating = true;
                    printf("minute %d: heating on at %d.%d\n", minute, room / 10, room % 10);
                } else if (room > target + 5 && heating) {
                    heating = false;
                    printf("minute %d: heating off at %d.%d\n", minute, room / 10, room % 10);
                }

                room += heating ? 2 : -1;
                if (room < 50) {
                    room = 50;
                }
            }
            printf("Room %d.%d, target %d.%d, heating %s\n", room / 10, room % 10,
                   target / 10, target % 10, heating ? "on" : "off");
            break;
        }

        case 'q':
            running = false;
            break;

        default:
            printf("Unknown command.\n");
            break;
        }

        /* Throw away the rest of the line. */
        int c = getchar();
        while (c != '\n' && c != EOF) {
            c = getchar();
        }
    }

    printf("Goodbye.\n");
    return 0;
}

#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { SPEED = 0x0B4, ENGINE = 0x1F0, LIMIT = 50 };

struct frame {
    long time;                                  /* ms */
    unsigned int id;
    int length;
    unsigned int data[8];
};

static bool parse(const char *line, struct frame *f)
{
    long seconds = 0;
    long ms = 0;
    int used = 0;

    *f = (struct frame){0};
    if (sscanf(line, "(%ld.%3ld) %n", &seconds, &ms, &used) != 2 || used == 0
        || seconds < 0 || seconds > 1000000) {
        return false;
    }
    line += used;
    if (strspn(line, "0123456789ABCDEFabcdef") != 3 || line[3] != '#') {
        return false;
    }
    sscanf(line, "%3x", &f->id);
    line += 4;
    while (isxdigit((unsigned char)line[0]) && isxdigit((unsigned char)line[1])) {
        if (f->length == 8) {
            return false;
        }
        sscanf(line, "%2x", &f->data[f->length]);
        f->length++;
        line += 2;
    }
    f->time = seconds * 1000 + ms;
    return f->id <= 0x7FF && line[strspn(line, " \r\n")] == '\0';
}

static void print_time(long ms)
{
    printf("%ld.%03ld ", ms / 1000, ms % 1000);
}

int main(void)
{
    char line[100];
    int number = 0;
    bool any = false;                           /* was there a speed so far? */
    bool reported = false;
    long last = 0;
    unsigned int counter = 0;

    while (fgets(line, sizeof line, stdin) != NULL) {
        struct frame f;

        number++;
        if (!parse(line, &f)) {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }
        if (any && !reported && f.time - last > LIMIT) {
            print_time(f.time);
            printf("speed missing\n");
            reported = true;
        }
        if (f.id == SPEED && f.length == 8) {
            unsigned int speed = f.data[0] << 8 | f.data[1];
            unsigned int now = f.data[7] & 15;
            unsigned int lost = any ? (now - counter - 1) & 15 : 0;

            print_time(f.time);
            printf("speed %u.%02u%s", speed / 100, speed % 100, f.data[2] & 1 ? " brake" : "");
            if (lost > 0) {
                printf(" (%u lost)", lost);
            }
            printf("\n");
            any = true;
            reported = false;
            last = f.time;
            counter = now;
        } else if (f.id == ENGINE && f.length >= 2 && f.data[1] <= 100) {
            print_time(f.time);
            printf("engine %d fuel %u\n", (int)f.data[0] - 40, f.data[1]);
        }
    }
    return 0;
}

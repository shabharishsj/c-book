#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define SIZE 16
#define LINE_SIZE 100

static int memory[SIZE];

/* false after a message if one of the places does not exist. */
static bool check(int place, int count)
{
    for (int i = 0; i < count; i++) {
        if (place < 0 || place >= SIZE - i) {
            printf("no memory at %d\n", place < 0 ? place : SIZE);
            return false;
        }
    }
    return true;
}

static void examine(int place, int count)
{
    if (!check(place, count)) {
        return;
    }
    for (int i = 0; i < count; i++) {
        printf("%s%d", i > 0 ? " " : "", memory[place + i]);
    }
    printf("\n");
}

/* false: end the program. */
static bool run(const char *line)
{
    int place = 0;
    int number = 0;

    if (strcmp(line, "q") == 0) {
        return false;
    }
    if (sscanf(line, "p %d", &place) == 1) {
        if (check(place, 1)) {
            printf("memory[%d] = %d\n", place, memory[place]);
        }
    } else if (sscanf(line, "x %d %d", &place, &number) == 2 && number > 0) {
        examine(place, number);
    } else if (sscanf(line, "set %d %d", &place, &number) == 2) {
        if (check(place, 1)) {
            memory[place] = number;
        }
    } else {
        printf("unknown command\n");
    }
    return true;
}

int main(void)
{
    char line[LINE_SIZE] = "";
    char last[LINE_SIZE] = "";

    for (int i = 0; i < SIZE; i++) {
        memory[i] = i * i;
    }
    while (fgets(line, sizeof line, stdin) != NULL) {
        line[strcspn(line, "\n")] = '\0';
        if (line[0] != '\0') {
            strcpy(last, line);
        }
        if (last[0] != '\0' && !run(last)) {
            break;
        }
    }
    return 0;
}

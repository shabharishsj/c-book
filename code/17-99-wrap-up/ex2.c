#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MOST = 30, NAME = 16 };

int main(int argc, char *argv[])
{
    char line[100];
    char *end = NULL;
    long capacity = argc == 2 ? strtol(argv[1], &end, 10) : 0;
    char largest_name[NAME] = "";
    double largest = -1;
    double total = 0;
    int count = 0;

    if (argc != 2 || end == argv[1] || *end != '\0' || capacity < 1 || capacity > 1000000) {
        fprintf(stderr, "Usage: ex2 CAPACITY\n");
        return 2;
    }
    while (fgets(line, sizeof line, stdin) != NULL) {
        char name[NAME] = "";
        char rest[2] = "";
        long microamps = 0;
        long active = 0;
        long every = 0;

        if (count == MOST
            || sscanf(line, "%15s %ld %ld %ld %1s", name, &microamps, &active, &every, rest) != 4
            || microamps < 0 || microamps > 10000000 || active < 1 || every > 1000000000
            || active > every) {
            fprintf(stderr, "line %d: wrong\n", count + 1);
            return 2;
        }
        count++;

        double average = (double)microamps * (double)active / (double)every;

        printf("%s: %.1f uA\n", name, average);
        total += average;
        if (average > largest) {
            largest = average;
            strcpy(largest_name, name);
        }
    }
    printf("all: %.1f uA\n", total);
    if (total > 0) {
        printf("lasts %.0f days\n", floor((double)capacity * 1000 / total / 24));
        printf("most: %s (%.0f%%)\n", largest_name, largest / total * 100);
    }
    return 0;
}

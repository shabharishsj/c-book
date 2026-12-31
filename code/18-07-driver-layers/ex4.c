#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { FILES = 50, USES = 200, NAME = 16 };

struct file {
    char name[NAME];
    int layer;
};

struct use {
    char who[NAME];
    char what[NAME];
};

/* 0 if there is no such file. */
static int layer_of(const struct file *files, int count, const char *name)
{
    for (int i = 0; i < count; i++) {
        if (strcmp(files[i].name, name) == 0) {
            return files[i].layer;
        }
    }
    return 0;
}

int main(void)
{
    static struct file files[FILES];
    static struct use uses[USES];
    char line[100];
    int file_count = 0;
    int use_count = 0;
    int number = 0;
    int problems = 0;

    while (fgets(line, sizeof line, stdin) != NULL) {
        struct file f = {0};
        struct use u = {0};
        char rest[2] = "";

        number++;
        if (sscanf(line, "layer %d %15s %1s", &f.layer, f.name, rest) == 2 && f.layer >= 1
            && f.layer <= 9 && file_count < FILES && layer_of(files, file_count, f.name) == 0) {
            files[file_count] = f;
            file_count++;
        } else if (sscanf(line, "uses %15s %15s %1s", u.who, u.what, rest) == 2
                   && use_count < USES) {
            uses[use_count] = u;
            use_count++;
        } else {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }
    }
    for (int i = 0; i < use_count; i++) {
        int from = layer_of(files, file_count, uses[i].who);
        int to = layer_of(files, file_count, uses[i].what);

        if (from == 0 || to == 0) {
            fprintf(stderr, "unknown: %s\n", from == 0 ? uses[i].who : uses[i].what);
            return 2;
        }
        printf("%s uses %s: ", uses[i].who, uses[i].what);
        if (to > from) {
            printf("upwards\n");
            problems++;
        } else if (from - to > 1) {
            printf("skips %d\n", from - to - 1);
            problems++;
        } else {
            printf("ok\n");
        }
    }
    printf("%d problems\n", problems);
    return problems > 0;
}

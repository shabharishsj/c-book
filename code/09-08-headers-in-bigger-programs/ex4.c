#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { FILES = 50, INCLUDES = 10, NAME = 32 };

struct file {
    char name[NAME];
    int includes[INCLUDES];     /* numbers of other files */
    int include_count;
    bool visited;
};

static struct file files[FILES];
static int file_count;

/* The number of the file, which is created if it is new. -1: too many. */
static int number_of(const char *name)
{
    for (int i = 0; i < file_count; i++) {
        if (strcmp(files[i].name, name) == 0) {
            return i;
        }
    }
    if (file_count == FILES) {
        return -1;
    }
    snprintf(files[file_count].name, NAME, "%s", name);
    file_count++;
    return file_count - 1;
}

static void read_line(char *line)
{
    const char *word = strtok(line, " \n");
    int owner = word != NULL ? number_of(word) : -1;

    while (owner >= 0 && (word = strtok(NULL, " \n")) != NULL) {
        struct file *f = &files[owner];
        int n = number_of(word);

        if (n >= 0 && f->include_count < INCLUDES) {
            f->includes[f->include_count] = n;
            f->include_count++;
        }
    }
}

/* Is there a way from one file back to the target? path collects it. */
static bool search(int from, int target, int path[], int *length)
{
    files[from].visited = true;
    path[*length] = from;
    (*length)++;
    for (int i = 0; i < files[from].include_count; i++) {
        int next = files[from].includes[i];

        if (next == target) {
            return true;
        }
        if (!files[next].visited && search(next, target, path, length)) {
            return true;
        }
    }
    (*length)--;
    return false;
}

int main(void)
{
    char line[512] = "";

    while (fgets(line, sizeof line, stdin) != NULL) {
        read_line(line);
    }
    for (int start = 0; start < file_count; start++) {
        int path[FILES] = {0};
        int length = 0;

        for (int i = 0; i < file_count; i++) {
            files[i].visited = false;
        }
        if (search(start, start, path, &length)) {
            for (int i = 0; i < length; i++) {
                printf("%s -> ", files[path[i]].name);
            }
            printf("%s\n", files[start].name);
            return 1;
        }
    }
    printf("no circle\n");
    return 0;
}

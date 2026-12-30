#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { FILES = 50, INCLUDES = 10, NAME = 32 };

struct file {
    char name[NAME];
    int includes[INCLUDES];
    int include_count;
    bool visited;
};

static struct file files[FILES];
static int file_count;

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

/* Hands back the number of the first file in the line, or -1. */
static int read_line(char *line)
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
    return owner;
}

static bool reaches(int from, int target)
{
    if (from == target) {
        return true;
    }
    files[from].visited = true;
    for (int i = 0; i < files[from].include_count; i++) {
        int next = files[from].includes[i];

        if (!files[next].visited && reaches(next, target)) {
            return true;
        }
    }
    return false;
}

static bool is_source(const char *name)
{
    size_t length = strlen(name);

    return length > 2 && strcmp(name + length - 2, ".c") == 0;
}

int main(void)
{
    char line[512] = "";
    int changed = -1;
    int sources = 0;
    int affected = 0;

    if (fgets(line, sizeof line, stdin) != NULL) {
        changed = read_line(line);
    }
    while (fgets(line, sizeof line, stdin) != NULL) {
        read_line(line);
    }
    if (changed < 0) {
        return 1;
    }
    for (int i = 0; i < file_count; i++) {
        if (!is_source(files[i].name)) {
            continue;
        }
        for (int k = 0; k < file_count; k++) {
            files[k].visited = false;
        }
        sources++;
        if (reaches(i, changed)) {
            printf("%s\n", files[i].name);
            affected++;
        }
    }
    printf("%d of %d\n", affected, sources);
    return 0;
}

#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

enum { MOST = 100, NAME = 256 };

static void create(const char *name, const char *text)
{
    FILE *file = fopen(name, "w");

    if (file != NULL) {
        fputs(text, file);
        fclose(file);
    }
}

static int compare(const void *a, const void *b)
{
    return strcmp(a, b);
}

static void list(const char *folder)
{
    static char names[MOST][NAME];
    size_t count = 0;
    DIR *dir = opendir(folder);

    if (dir == NULL) {
        perror(folder);
        return;
    }
    for (struct dirent *e = readdir(dir); e != NULL && count < MOST; e = readdir(dir)) {
        if (strcmp(e->d_name, ".") != 0 && strcmp(e->d_name, "..") != 0) {
            snprintf(names[count], NAME, "%s", e->d_name);
            count++;
        }
    }
    closedir(dir);
    qsort(names, count, NAME, compare);
    for (size_t i = 0; i < count; i++) {
        char path[1024];
        struct stat info;

        snprintf(path, sizeof path, "%s/%.255s", folder, names[i]);
        if (stat(path, &info) == -1) {
            printf("%s: not found\n", names[i]);
        } else {
            printf("%s: %lld\n", names[i], (long long)info.st_size);
        }
    }
}

int main(void)
{
    mkdir("ex3-box", 0755);
    create("ex3-box/pear", "green");
    create("ex3-box/apple", "red");
    list("ex3-box");
    unlink("ex3-box/pear");
    unlink("ex3-box/apple");
    rmdir("ex3-box");
    return 0;
}

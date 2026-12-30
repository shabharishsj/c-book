#include <dirent.h>
#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

enum { BEST = 5, PATH = 4096 };

struct file {
    long long size;
    char path[PATH];
};

struct ranking {
    struct file files[BEST];        /* the largest one first */
    int count;
};

static bool before(long long size, const char *path, const struct file *other)
{
    return size != other->size ? size > other->size : strcmp(path, other->path) < 0;
}

/* Puts the file into its place, if it belongs to the best ones. */
static void offer(struct ranking *r, long long size, const char *path)
{
    int place = r->count;

    while (place > 0 && before(size, path, &r->files[place - 1])) {
        place--;
    }
    if (place == BEST) {
        return;
    }
    if (r->count < BEST) {
        r->count++;
    }
    for (int i = r->count - 1; i > place; i--) {
        r->files[i] = r->files[i - 1];
    }
    r->files[place].size = size;
    snprintf(r->files[place].path, PATH, "%s", path);
}

/* false with errno set if the folder cannot be opened. */
static bool search(struct ranking *r, const char *folder)
{
    DIR *dir = opendir(folder);

    if (dir == NULL) {
        return false;
    }
    for (struct dirent *e = readdir(dir); e != NULL; e = readdir(dir)) {
        char path[PATH];
        struct stat info;

        if (strcmp(e->d_name, ".") == 0 || strcmp(e->d_name, "..") == 0) {
            continue;
        }
        if (snprintf(path, sizeof path, "%s/%s", folder, e->d_name) >= PATH) {
            continue;                           /* too long */
        }
        if (lstat(path, &info) == -1) {
            fprintf(stderr, "ex5: %s: %s\n", path, strerror(errno));
        } else if (S_ISREG(info.st_mode)) {
            offer(r, (long long)info.st_size, path);
        } else if (S_ISDIR(info.st_mode) && !search(r, path)) {
            fprintf(stderr, "ex5: %s: %s\n", path, strerror(errno));
        }
    }
    closedir(dir);
    return true;
}

int main(int argc, char *argv[])
{
    static struct ranking r;

    if (argc != 2) {
        fprintf(stderr, "Usage: ex5 FOLDER\n");
        return 2;
    }
    if (!search(&r, argv[1])) {
        fprintf(stderr, "ex5: %s: %s\n", argv[1], strerror(errno));
        return 1;
    }
    for (int i = 0; i < r.count; i++) {
        printf("%lld %s\n", r.files[i].size, r.files[i].path);
    }
    return 0;
}

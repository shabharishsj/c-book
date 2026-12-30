#include <dirent.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

/* All bytes in the files below this path. */
static long long total(const char *path)
{
    struct stat info;

    if (lstat(path, &info) == -1) {
        perror(path);
        return 0;
    }
    if (!S_ISDIR(info.st_mode)) {
        return S_ISREG(info.st_mode) ? info.st_size : 0;
    }

    DIR *dir = opendir(path);

    if (dir == NULL) {
        perror(path);
        return 0;
    }

    long long sum = 0;

    for (struct dirent *e = readdir(dir); e != NULL; e = readdir(dir)) {
        char inside[4096];

        if (strcmp(e->d_name, ".") == 0 || strcmp(e->d_name, "..") == 0) {
            continue;
        }
        if (snprintf(inside, sizeof inside, "%s/%s", path, e->d_name) < (int)sizeof inside) {
            sum += total(inside);
        }
    }
    closedir(dir);
    return sum;
}

int main(int argc, char *argv[])
{
    const char *path = argc > 1 ? argv[1] : ".";

    printf("%lld bytes in %s\n", total(path), path);
    return 0;
}

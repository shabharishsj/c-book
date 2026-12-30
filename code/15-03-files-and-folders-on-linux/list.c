#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

int main(int argc, char *argv[])
{
    const char *folder = argc > 1 ? argv[1] : ".";
    DIR *dir = opendir(folder);

    if (dir == NULL) {
        perror(folder);
        return 1;
    }

    struct dirent *entry = NULL;

    while (errno = 0, (entry = readdir(dir)) != NULL) {
        char path[4096];
        struct stat info;

        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
            continue;                   /* this folder, and the one above */
        }

        int length = snprintf(path, sizeof path, "%s/%s", folder, entry->d_name);

        if (length < 0 || (size_t)length >= sizeof path) {
            fprintf(stderr, "%s: name too long\n", entry->d_name);
        } else if (lstat(path, &info) == -1) {
            perror(path);
        } else {
            printf("%8lld %s%s\n", (long long)info.st_size, entry->d_name,
                   S_ISDIR(info.st_mode) ? "/" : "");
        }
    }
    if (errno != 0) {
        perror(folder);
    }
    closedir(dir);
    return 0;
}

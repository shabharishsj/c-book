#include <stdio.h>
#include <sys/stat.h>
#include <time.h>

static const char *kind_of(mode_t mode)
{
    if (S_ISREG(mode)) {
        return "file";
    }
    if (S_ISDIR(mode)) {
        return "folder";
    }
    return "something else";
}

int main(int argc, char *argv[])
{
    for (int i = 1; i < argc; i++) {
        struct stat info;
        char when[40] = "";

        if (stat(argv[i], &info) == -1) {
            perror(argv[i]);
            continue;
        }
        strftime(when, sizeof when, "%Y-%m-%d %H:%M", localtime(&info.st_mtime));
        printf("%s: %s, %lld bytes, %03o, changed %s\n", argv[i], kind_of(info.st_mode),
               (long long)info.st_size, (unsigned)(info.st_mode & 0777), when);
    }
    return 0;
}

#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

static void print_kind(const struct stat *info)
{
    if (S_ISREG(info->st_mode)) {
        printf("file (%lld bytes)\n", (long long)info->st_size);
    } else if (S_ISDIR(info->st_mode)) {
        printf("folder\n");
    } else if (S_ISLNK(info->st_mode)) {
        printf("symbolic link\n");
    } else if (S_ISCHR(info->st_mode) || S_ISBLK(info->st_mode)) {
        printf("device\n");
    } else {
        printf("something else\n");
    }
}

int main(int argc, char *argv[])
{
    int result = 0;

    if (argc < 2) {
        fprintf(stderr, "Usage: ex4 NAME...\n");
        return 2;
    }
    for (int i = 1; i < argc; i++) {
        struct stat info;

        printf("%s: ", argv[i]);
        if (lstat(argv[i], &info) == -1) {
            printf("%s\n", strerror(errno));
            result = 1;
        } else {
            print_kind(&info);
        }
    }
    return result;
}

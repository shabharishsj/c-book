#include <dirent.h>
#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>

static void create(const char *name, const char *text)
{
    FILE *file = fopen(name, "w");

    if (file != NULL) {
        fputs(text, file);
        fclose(file);
    }
}

static void list(const char *folder)
{
    DIR *dir = opendir(folder);

    if (dir == NULL) {
        perror(folder);
        return;
    }
    for (struct dirent *e = readdir(dir); e != NULL; e = readdir(dir)) {
        struct stat info;

        if (stat(e->d_name, &info) == -1) {
            printf("%s: not found\n", e->d_name);
        } else {
            printf("%s: %lld\n", e->d_name, (long long)info.st_size);
        }
    }
    closedir(dir);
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

#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>

int main(void)
{
    struct stat info;
    FILE *file = fopen("decimal.tmp", "w");

    if (file == NULL) {
        return 1;
    }
    fclose(file);
    chmod("decimal.tmp", 644);
    if (stat("decimal.tmp", &info) == 0) {
        printf("%03o\n", (unsigned)(info.st_mode & 0777));
    }
    unlink("decimal.tmp");
    return 0;
}

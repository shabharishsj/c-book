#include <errno.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    const char *names[] = {"a.tmp", "/tmp/.", "b.tmp"};
    int failed = 0;

    for (int i = 0; i < 3; i++) {
        remove(names[i]);
        if (errno = ENOENT) {
            printf("cannot delete ");
            printf("\"%s\": ", names[i]);
            printf("%s\n", strerror(errno));
            failed++;
        }
    }
    printf("3 files: %d not deleted\n", failed);
    return 0;
}

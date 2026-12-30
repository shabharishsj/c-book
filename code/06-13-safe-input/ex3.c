#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void)
{
    char line[40] = "";
    long sum = 0;

    while (fgets(line, sizeof line, stdin) != NULL) {
        char *end = NULL;

        line[strcspn(line, "\n")] = '\0';
        if (line[0] == '\0') {
            break;
        }

        errno = 0;
        long n = strtol(line, &end, 10);

        if (end == line || *end != '\0' || errno == ERANGE) {
            printf("not a number: %s\n", line);
        } else {
            sum += n;
        }
    }
    printf("sum %ld\n", sum);
    return 0;
}

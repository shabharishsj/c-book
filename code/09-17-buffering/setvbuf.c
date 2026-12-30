#include <stdio.h>

int main(void)
{
    FILE *log = fopen("run.log", "w");

    if (log == NULL) {
        perror("run.log");
        return 1;
    }
    if (setvbuf(log, NULL, _IOLBF, BUFSIZ) != 0) {      /* line by line */
        fprintf(stderr, "cannot set the buffer\n");
    }
    fprintf(log, "started\n");                          /* is written now */
    fprintf(log, "no newline yet");                     /* is waiting */
    fclose(log);
    remove("run.log");
    printf("ok\n");
    return 0;
}

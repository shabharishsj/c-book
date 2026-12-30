#include <stdio.h>
#include <stdlib.h>

static void log_line(FILE *log, const char *text)
{
    fprintf(log, "%s\n", text);
    fflush(log);
}

/* Prints the content of the file. */
static void show(const char *name)
{
    FILE *file = fopen(name, "r");
    char line[80] = "";

    while (file != NULL && fgets(line, sizeof line, file) != NULL) {
        printf("%s", line);
    }
    if (file != NULL) {
        fclose(file);
    }
}

int main(void)
{
    FILE *log = fopen("ex3.tmp", "w");

    if (log == NULL) {
        return 1;
    }
    log_line(log, "started");
    printf("Ready? ");
    fflush(stdout);
    fprintf(stderr, "(yes)\n");
    log_line(log, "answered");
    log_line(log, "crash");

    show("ex3.tmp");
    remove("ex3.tmp");
    fflush(stdout);
    _Exit(0);
}

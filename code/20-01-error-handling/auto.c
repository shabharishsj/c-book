#include <stdio.h>

static void close_file(FILE **file)
{
    if (*file != NULL) {
        fclose(*file);
        printf("closed\n");
    }
}

#define AUTO_CLOSE __attribute__((cleanup(close_file)))

static int work(int stop_early)
{
    AUTO_CLOSE FILE *file = tmpfile();

    if (file == NULL) {
        return -1;
    }
    if (stop_early) {
        return 1;               /* closed here, too */
    }
    printf("working\n");
    return 0;
}

int main(int argc, char *argv[])
{
    (void)argv;
    printf("result %d\n", work(0));
    printf("result %d\n", work(argc > 1));
    return 0;
}

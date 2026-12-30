#include <stdio.h>
#include <stdlib.h>

static const char *const file_name = "score.tmp";

static void play(int score)
{
    int record = 0;
    FILE *file = fopen(file_name, "r");

    if (file != NULL) {                     /* no file: no record yet */
        if (fscanf(file, "%d", &record) != 1) {
            record = 0;
        }
        fclose(file);
    }

    if (score <= record) {
        printf("record stays %d\n", record);
        return;
    }
    file = fopen(file_name, "w");
    if (file == NULL) {
        perror(file_name);
        return;
    }
    fprintf(file, "%d\n", score);
    if (fclose(file) != 0) {
        perror(file_name);
        return;
    }
    printf("new record: %d\n", score);
}

int main(int argc, char *argv[])
{
    remove(file_name);
    for (int i = 1; i < argc; i++) {
        play(atoi(argv[i]));
    }
    remove(file_name);
    return 0;
}

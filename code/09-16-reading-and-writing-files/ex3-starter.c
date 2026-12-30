#include <stdio.h>
#include <stdlib.h>

static const char *const file_name = "score.tmp";

static void play(int score)
{
    int record = 0;
    FILE *file = fopen(file_name, "w");

    fscanf(file, "%d", &record);

    if (score > record) {
        file = fopen(file_name, "a");
        fprintf(file, "%d", score);
        printf("new record: %d\n", score);
    } else {
        printf("record stays %d\n", record);
    }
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

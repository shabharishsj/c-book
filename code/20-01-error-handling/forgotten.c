/* BROKEN - do not copy */
#include <stdio.h>
#include <stdlib.h>

#include "status.h"

static enum status count_words(const char *name, int *words)
{
    enum status status = STATUS_OK;
    char word[40];
    FILE *file = fopen(name, "r");

    if (file == NULL) {
        goto done;
    }
    while (fscanf(file, "%39s", word) == 1) {
        (*words)++;
    }
    fclose(file);
done:
    return status;
}

int main(void)
{
    int words = 0;
    enum status status = count_words("no-such-file.txt", &words);

    printf("%s: %d words\n", status_text(status), words);
    return 0;
}

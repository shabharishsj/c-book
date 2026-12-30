#include <errno.h>
#include <stdbool.h>
#include <stdio.h>

/* Either the new content is there completely, or the old one still is. */
static bool save(const char *name, const char *content)
{
    char temporary[256] = "";
    int length = snprintf(temporary, sizeof temporary, "%s.new", name);

    if (length < 0 || (size_t)length >= sizeof temporary) {
        return false;
    }

    FILE *file = fopen(temporary, "w");         /* 1. write a new file */

    if (file == NULL) {
        return false;
    }
    fputs(content, file);

    bool ok = !ferror(file);

    if (fclose(file) != 0) {                    /* 2. check everything */
        ok = false;
    }
    if (ok && rename(temporary, name) == 0) {   /* 3. swap the names */
        return true;
    }

    int error = errno;                          /* remove could change it */

    remove(temporary);
    errno = error;
    return false;
}

int main(void)
{
    char line[40] = "";

    if (!save("settings.tmp", "target = 20\n") || !save("settings.tmp", "target = 21\n")) {
        perror("settings.tmp");
        return 1;
    }

    FILE *file = fopen("settings.tmp", "r");

    if (file != NULL) {
        if (fgets(line, sizeof line, file) != NULL) {
            printf("%s", line);
        }
        fclose(file);
    }
    remove("settings.tmp");
    return 0;
}

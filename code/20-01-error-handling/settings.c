#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "error.h"

struct settings {
    int minutes;            /* 1 to 120 */
    int start;              /* hour, 0 to 23 */
};

/* Understands one line such as "start 6". */
MUST_USE static enum status read_line(const char *line, struct settings *s,
                                      struct error *e)
{
    char name[16];
    int value = 0;

    if (sscanf(line, "%15s %9d", name, &value) != 2) {
        return error_set(e, STATUS_BAD_FORMAT, "expected a name and a number");
    }
    if (strcmp(name, "minutes") == 0) {
        if (value < 1 || value > 120) {
            return error_set(e, STATUS_BAD_VALUE, "minutes must not be %d", value);
        }
        s->minutes = value;
    } else if (strcmp(name, "start") == 0) {
        if (value < 0 || value > 23) {
            return error_set(e, STATUS_BAD_VALUE, "start must not be %d", value);
        }
        s->start = value;
    } else {
        return error_set(e, STATUS_BAD_FORMAT, "unknown name \"%s\"", name);
    }
    return STATUS_OK;
}

/* After an error, *s is unchanged. */
MUST_USE static enum status settings_read(const char *file_name, struct settings *s,
                                          struct error *e)
{
    struct settings new = *s;           /* first work on a copy */
    enum status status = STATUS_OK;
    char line[80];
    FILE *file = fopen(file_name, "r");

    if (file == NULL) {
        return error_set(e, STATUS_NO_FILE, "settings \"%s\": %s", file_name,
                         strerror(errno));
    }
    for (int n = 1; status == STATUS_OK && fgets(line, sizeof line, file) != NULL; n++) {
        status = read_line(line, &new, e);
        if (status != STATUS_OK) {
            error_add(e, "settings \"%s\", line %d", file_name, n);
        }
    }
    if (status == STATUS_OK && ferror(file)) {      /* the end, or an error? */
        status = error_set(e, STATUS_NO_FILE, "settings \"%s\": cannot read", file_name);
    }
    fclose(file);                       /* only read, so its result does not matter */
    if (status == STATUS_OK) {
        *s = new;
    }
    return status;
}

int main(int argc, char *argv[])
{
    struct settings s = {.minutes = 10, .start = 20};
    struct error e = {0};

    if (settings_read(argc > 1 ? argv[1] : "good.txt", &s, &e) != STATUS_OK) {
        error_add(&e, "cannot start the garden");
        fprintf(stderr, "%s\n", e.text);
        return 1;
    }
    printf("watering at %d:00 for %d minutes\n", s.start, s.minutes);
    return 0;
}

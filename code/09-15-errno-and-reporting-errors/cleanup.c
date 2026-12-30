#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct report {
    char *title;
    int *values;
};

/* Returns false and sets errno if there is not enough memory.
   Then *r is empty. */
static bool report_init(struct report *r, const char *title, size_t count)
{
    int error = 0;

    *r = (struct report){0};
    r->title = malloc(strlen(title) + 1);
    if (r->title == NULL) {
        goto fail;
    }
    strcpy(r->title, title);
    r->values = calloc(count, sizeof *r->values);
    if (r->values == NULL) {
        goto fail;
    }
    return true;

fail:
    error = errno;              /* free could change it */
    free(r->values);
    free(r->title);
    *r = (struct report){0};
    errno = error;
    return false;
}

int main(void)
{
    struct report r = {0};

    if (!report_init(&r, "Rain", (size_t)-1)) {
        printf("no report: %s\n", strerror(errno));
    }
    if (report_init(&r, "Rain", 12)) {
        printf("%s: ok\n", r.title);
        free(r.values);
        free(r.title);
    }
    return 0;
}

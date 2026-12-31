#include <stdbool.h>
#include <stdio.h>

struct writer {
    FILE *file;
    bool failed;            /* once true, it stays true */
    int lines;
};

static void writer_open(struct writer *w, const char *name)
{
    *w = (struct writer){.file = fopen(name, "w")};
    w->failed = w->file == NULL;
}

static void writer_line(struct writer *w, const char *name, int value)
{
    if (w->failed) {
        return;
    }
    if (fprintf(w->file, "%s %d\n", name, value) < 0) {
        w->failed = true;
        return;
    }
    w->lines++;
}

/* The only place where one has to ask. */
static bool writer_close(struct writer *w)
{
    if (w->file != NULL && fclose(w->file) != 0) {
        w->failed = true;
    }
    w->file = NULL;
    return !w->failed;
}

int main(int argc, char *argv[])
{
    struct writer w;

    writer_open(&w, argc > 1 ? argv[1] : "report.txt");
    writer_line(&w, "minutes", 15);
    writer_line(&w, "start", 6);
    writer_line(&w, "litres", 150);
    if (!writer_close(&w)) {
        fprintf(stderr, "not saved\n");
        return 1;
    }
    printf("saved, %d lines\n", w.lines);
    return 0;
}

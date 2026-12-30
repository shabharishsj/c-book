#ifndef NOTES_H
#define NOTES_H

struct note {
    char *text;
    int lines;
};

/* NULL if the file is missing or too large, or if there is no memory. */
struct note *note_load(const char *name);
int note_average(const struct note *n);
void note_free(struct note *n);

#endif

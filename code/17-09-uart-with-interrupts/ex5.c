#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MOST = 2 + 20 + 1 + 2 };                 /* NN, command, *, SS */

struct message {
    char text[MOST + 1];
    int length;
    bool active;                                /* there was a ':' */
    bool too_long;
};

/* The command, or NULL if something is wrong. Changes the text. */
static const char *check(char *text, int *number)
{
    static const char allowed[] = "abcdefghijklmnopqrstuvwxyz0123456789. ";
    static const char hex[] = "0123456789ABCDEF";
    char *star = strchr(text, '*');
    unsigned int sum = 0;
    char expected[3] = "";

    if (star == NULL || strspn(text, "0123456789") < 2 || star - text < 3
        || strspn(text + 2, allowed) != (size_t)(star - text - 2) || strlen(star + 1) != 2) {
        return NULL;
    }
    for (const char *c = text; c < star; c++) {
        sum += (unsigned char)*c;
    }
    expected[0] = hex[sum >> 4 & 15];
    expected[1] = hex[sum & 15];
    if (strcmp(star + 1, expected) != 0) {
        return NULL;
    }
    *star = '\0';
    *number = (text[0] - '0') * 10 + (text[1] - '0');
    return text + 2;
}

static void finish(struct message *m, int own, int *wrong)
{
    int number = 0;
    const char *command = NULL;

    m->text[m->length] = '\0';
    if (!m->too_long) {
        command = check(m->text, &number);
    }
    if (command == NULL) {
        (*wrong)++;
    } else if (number == own) {
        printf("answer: %s\n", command);
    } else if (number == 0) {
        printf("execute: %s\n", command);
    }
    m->active = false;
}

int main(int argc, char *argv[])
{
    struct message m = {0};
    char *end = NULL;
    long own = argc == 2 ? strtol(argv[1], &end, 10) : 0;
    int wrong = 0;
    int c = 0;

    if (argc != 2 || end == argv[1] || *end != '\0' || own < 1 || own > 99) {
        fprintf(stderr, "Usage: ex5 NUMBER\n");
        return 2;
    }
    while ((c = getchar()) != EOF) {
        if (c == ':') {
            wrong += m.active;                  /* the old one was broken off */
            m = (struct message){.active = true};
        } else if (!m.active) {
            continue;
        } else if (c == '\n') {
            finish(&m, (int)own, &wrong);
        } else if (m.length == MOST) {
            m.too_long = true;
        } else {
            m.text[m.length] = (char)c;
            m.length++;
        }
    }
    printf("wrong %d\n", wrong);
    return 0;
}

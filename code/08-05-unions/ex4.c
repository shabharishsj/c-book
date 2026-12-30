#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MAX = 10 };
enum kind { KIND_NUMBER, KIND_TEXT };

struct value {
    enum kind kind;
    union {
        long number;
        char text[16];
    };
};

static struct value value_from(const char *word)
{
    struct value v = {.kind = KIND_NUMBER};
    char *end = NULL;

    errno = 0;
    v.number = strtol(word, &end, 10);
    if (end == word || *end != '\0' || errno != 0) {
        v = (struct value){.kind = KIND_TEXT};
        snprintf(v.text, sizeof v.text, "%s", word);
    }
    return v;
}

int main(void)
{
    struct value values[MAX];
    char word[16] = "";
    int count = 0;
    long sum = 0;

    while (count < MAX && scanf("%15s", word) == 1) {
        values[count] = value_from(word);
        count++;
    }
    for (int i = 0; i < count; i++) {
        switch (values[i].kind) {
        case KIND_NUMBER:
            printf("number %ld\n", values[i].number);
            sum += values[i].number;
            break;
        case KIND_TEXT:
            printf("text %s\n", values[i].text);
            break;
        }
    }
    printf("sum %ld\n", sum);
    return 0;
}

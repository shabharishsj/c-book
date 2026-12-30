#include <ctype.h>
#include <stdio.h>

struct question {
    const char *name;
    int (*ask)(int c);
};

static const struct question questions[] = {
    {"isalpha", isalpha}, {"isupper", isupper}, {"islower", islower},
    {"isdigit", isdigit}, {"isxdigit", isxdigit}, {"isalnum", isalnum},
    {"isspace", isspace}, {"isblank", isblank}, {"ispunct", ispunct},
    {"isprint", isprint}, {"isgraph", isgraph}, {"iscntrl", iscntrl}
};

enum { QUESTIONS = sizeof questions / sizeof questions[0] };

int main(void)
{
    /* unsigned char: the reason comes in the next section */
    const unsigned char samples[] = {'A', 'g', '7', '_', ' ', '\t', '\n'};
    const char *const names[] = {"A", "g", "7", "_", "' '", "\\t", "\\n"};
    const int count = sizeof samples / sizeof samples[0];

    printf("%-9s", "");
    for (int i = 0; i < count; i++) {
        printf("%4s", names[i]);
    }
    printf("\n");
    for (int q = 0; q < QUESTIONS; q++) {
        printf("%-9s", questions[q].name);
        for (int i = 0; i < count; i++) {
            printf("%4s", questions[q].ask(samples[i]) ? "yes" : ".");
        }
        printf("\n");
    }
    return 0;
}

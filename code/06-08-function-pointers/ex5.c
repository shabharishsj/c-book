#include <stdbool.h>
#include <stdio.h>

typedef bool (*Command)(void);

static const char *const names[] = {"up", "down", "show", "help", "quit"};
enum { COMMANDS = sizeof names / sizeof names[0] };

static int counter = 0;

static bool up(void)
{
    counter++;
    return true;
}

static bool down(void)
{
    counter--;
    return true;
}

static bool show(void)
{
    printf("%d\n", counter);
    return true;
}

static bool help(void)
{
    for (int i = 0; i < COMMANDS; i++) {
        printf("%s ", names[i]);
    }
    printf("\n");
    return true;
}

static bool quit(void)
{
    return false;
}

static const Command functions[] = {up, down, show, help, quit};

_Static_assert(sizeof functions / sizeof functions[0] == COMMANDS, "one function per name");

static bool same_text(const char *a, const char *b)
{
    while (*a != '\0' && *a == *b) {
        a++;
        b++;
    }
    return *a == *b;
}

static bool run(const char *word)
{
    for (int i = 0; i < COMMANDS; i++) {
        if (same_text(names[i], word)) {
            return functions[i]();
        }
    }
    printf("Unknown: %s\n", word);
    return true;
}

int main(void)
{
    char word[16] = "";

    while (scanf("%15s", word) == 1 && run(word)) {
        /* everything happens in run */
    }
    return 0;
}

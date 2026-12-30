#include <stdio.h>
#include <string.h>

static void explain_define(const char *text)
{
    const char *equals = strchr(text, '=');

    if (equals == NULL) {
        printf("set %s to 1\n", text);
    } else {
        printf("set %.*s to %s\n", (int)(equals - text), text, equals + 1);
    }
}

static void explain(const char *argument)
{
    printf("%s: ", argument);
    if (argument[0] != '-') {
        printf("a file\n");
        return;
    }
    if (argument[1] == '\0' || argument[2] == '\0') {
        printf("unknown\n");
        return;
    }

    const char *text = argument + 2;

    switch (argument[1]) {
    case 'I':
        printf("look for headers in %s\n", text);
        break;
    case 'L':
        printf("look for libraries in %s\n", text);
        break;
    case 'l':
        printf("link with lib%s\n", text);
        break;
    case 'O':
        printf("optimise, level %s\n", text);
        break;
    case 'D':
        explain_define(text);
        break;
    default:
        printf("unknown\n");
        break;
    }
}

int main(int argc, char *argv[])
{
    if (argc < 2) {
        fprintf(stderr, "Usage: ex4 OPTION...\n");
        return 2;
    }
    for (int i = 1; i < argc; i++) {
        explain(argv[i]);
    }
    return 0;
}

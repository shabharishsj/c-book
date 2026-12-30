#include <stdio.h>
#include <string.h>

static int count = 0;
static int failures = 0;

static void print_text(const char *text)
{
    if (text == NULL) {
        printf("NULL");
    } else {
        printf("\"%s\"", text);
    }
}

static void check_text(const char *name, const char *expected, const char *actual)
{
    int place = 0;

    count++;
    if (expected != NULL && actual != NULL) {
        if (strcmp(expected, actual) == 0) {
            return;
        }
        while (expected[place] == actual[place]) {
            place++;
        }
    } else if (expected == actual) {
        return;
    }
    failures++;
    printf("%s: expected ", name);
    print_text(expected);
    printf(", got ");
    print_text(actual);
    printf(", first difference at %d\n", place);
}

int main(void)
{
    check_text("greeting", "Hello Ada", "Hello Ada");
    check_text("city", "Kolkata", "Kolkota");
    check_text("short", "abc", "ab");
    check_text("nothing", NULL, NULL);
    check_text("missing", "abc", NULL);
    printf("%d checks, %d failed\n", count, failures);
    return 0;
}

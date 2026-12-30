#include <stdio.h>
#include <string.h>

static int count = 0;
static int failures = 0;

static void check_text(const char *name, const char *expected, const char *actual)
{
    /* your code here */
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

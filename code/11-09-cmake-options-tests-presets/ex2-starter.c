#include <stdio.h>
#include <string.h>

struct test {
    const char *name;
    int (*run)(void);
};

static int test_length(void)
{
    return strlen("four") == 4 ? 0 : 1;
}

static int test_order(void)
{
    return strcmp("Zebra", "apple") > 0 ? 0 : 1;    /* wrong on purpose */
}

static int test_search(void)
{
    return strchr("tank", 'x') == NULL ? 0 : 1;
}

static int run_all(const struct test *tests, int count)
{
    /* your code here */
    return 0;
}

int main(void)
{
    static const struct test tests[] = {
        {"length", test_length},
        {"order", test_order},
        {"search", test_search},
    };
    int failures = run_all(tests, 3);

    printf("exit status %d\n", failures == 0 ? 0 : 8);
    return 0;
}

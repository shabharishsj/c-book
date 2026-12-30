#include <stdio.h>

/* Negative: a is older. 0: equal. Positive: a is newer. */
static int compare_versions(const char *a, const char *b)
{
    int left[3] = {0};
    int right[3] = {0};

    sscanf(a, "%d.%d.%d", &left[0], &left[1], &left[2]);
    sscanf(b, "%d.%d.%d", &right[0], &right[1], &right[2]);
    for (int i = 0; i < 3; i++) {
        if (left[i] != right[i]) {
            return left[i] < right[i] ? -1 : 1;
        }
    }
    return 0;
}

static void compare(const char *a, const char *b)
{
    int result = compare_versions(a, b);

    printf("%s is %s %s\n", a,
           result < 0 ? "older than" : result > 0 ? "newer than" : "the same as",
           b);
}

int main(void)
{
    compare("1.2.0", "1.3.0");
    compare("1.9.0", "1.10.0");
    compare("2.0.0", "1.99.99");
    compare("1.2.0", "1.2.0");
    return 0;
}

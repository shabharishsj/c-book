#include <stdbool.h>
#include <stdio.h>

static int culprit = 0;
static int tests = 0;

static bool is_bad(int commit)
{
    tests++;
    return commit >= culprit;
}

/* Commit 0 is good, commit count - 1 is bad. */
static int first_bad(int count, bool (*test)(int commit))
{
    int good = 0;
    int bad = count - 1;

    while (bad - good > 1) {
        int middle = good + (bad - good) / 2;

        if (test(middle)) {
            bad = middle;
        } else {
            good = middle;
        }
    }
    return bad;
}

int main(void)
{
    const int culprits[] = {13, 1, 999};

    for (int i = 0; i < 3; i++) {
        culprit = culprits[i];
        tests = 0;

        int found = first_bad(1000, is_bad);

        printf("%d, %s\n", found, tests <= 10 ? "at most 10 tests" : "too many");
    }
    return 0;
}

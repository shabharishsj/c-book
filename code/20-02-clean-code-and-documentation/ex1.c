#include <stdio.h>

#define MAX_POINTS 100

enum result { RESULT_INVALID, RESULT_PASSED, RESULT_FAILED };

static enum result judge_exam(int points, int pass_limit)
{
    if (points < 0 || points > MAX_POINTS) {
        return RESULT_INVALID;
    }
    return points >= pass_limit ? RESULT_PASSED : RESULT_FAILED;
}

static const char *result_text(enum result result)
{
    switch (result) {
    case RESULT_INVALID: return "invalid";
    case RESULT_PASSED:  return "passed";
    case RESULT_FAILED:  return "failed";
    }
    return "?";
}

int main(void)
{
    printf("%s %s %s\n", result_text(judge_exam(70, 50)),
           result_text(judge_exam(30, 50)), result_text(judge_exam(120, 50)));
    return 0;
}

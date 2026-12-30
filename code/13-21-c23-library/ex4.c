#include <inttypes.h>
#include <stdckdint.h>
#include <stdint.h>
#include <stdio.h>

enum outcome { FINE, TOO_LARGE, NOT_UNDERSTOOD };

[[nodiscard]] static enum outcome calculate(int64_t a, char sign, int64_t b, int64_t *result)
{
    bool overflow = false;

    switch (sign) {
    case '+': overflow = ckd_add(result, a, b); break;
    case '-': overflow = ckd_sub(result, a, b); break;
    case '*': overflow = ckd_mul(result, a, b); break;
    default:  return NOT_UNDERSTOOD;
    }
    return overflow ? TOO_LARGE : FINE;
}

int main(void)
{
    char line[100] = {};

    while (fgets(line, sizeof line, stdin) != nullptr) {
        int64_t a = 0;
        int64_t b = 0;
        int64_t result = 0;
        char sign = '?';
        enum outcome outcome = NOT_UNDERSTOOD;

        if (sscanf(line, "%" SCNd64 " %c %" SCNd64, &a, &sign, &b) == 3) {
            outcome = calculate(a, sign, b, &result);
        }
        switch (outcome) {
        case FINE:           printf("%" PRId64 "\n", result); break;
        case TOO_LARGE:      printf("too large\n"); break;
        case NOT_UNDERSTOOD: printf("not understood\n"); break;
        }
    }
    return 0;
}

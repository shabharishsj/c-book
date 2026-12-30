#include <stdio.h>
#include <string.h>

enum line_kind { LINE_NONE, LINE_COVERED, LINE_MISSED };

static enum line_kind parse_line(const char *text, int *number)
{
    /* your code here */
    return LINE_NONE;
}

int main(void)
{
    char line[500] = "";
    int covered = 0;
    int missed = 0;

    while (fgets(line, sizeof line, stdin) != NULL) {
        int number = 0;
        enum line_kind kind = parse_line(line, &number);

        if (kind == LINE_COVERED) {
            covered++;
        } else if (kind == LINE_MISSED) {
            missed++;
            printf("never: line %d\n", number);
        }
    }
    printf("%d of %d lines\n", covered, covered + missed);
    return 0;
}

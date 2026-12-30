#include <stdbool.h>
#include <stdio.h>
#include <string.h>

static bool is_assignment_in_if(const char *line)
{
    /* your code here */
    return false;
}

static bool is_empty_body(const char *line)
{
    /* your code here */
    return false;
}

int main(void)
{
    char line[300] = "";
    int number = 0;

    while (fgets(line, sizeof line, stdin) != NULL) {
        number++;
        line[strcspn(line, "\n")] = '\0';
        if (is_assignment_in_if(line)) {
            printf("%d: assignment in a condition\n", number);
        }
        if (is_empty_body(line)) {
            printf("%d: empty body\n", number);
        }
    }
    return 0;
}

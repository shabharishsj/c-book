#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define MAX_FUNCTIONS  50
#define MAX_LINES    1000

struct name {
    char text[41];
};

static char lines[MAX_LINES][202];
static struct name names[MAX_FUNCTIONS];
static bool calls[MAX_FUNCTIONS][MAX_FUNCTIONS];

/* The word that ends directly in front of paren. It may be empty. */
static struct name word_before(const char *line, const char *paren)
{
    struct name word = {""};
    const char *start = paren;

    while (start > line && (isalnum((unsigned char)start[-1]) || start[-1] == '_')) {
        start--;
    }
    snprintf(word.text, sizeof word.text, "%.*s", (int)(paren - start), start);
    return word;
}

static bool begins_function(const char *line)
{
    return (isalpha((unsigned char)line[0]) || line[0] == '_')
        && strchr(line, '(') != NULL && strchr(line, ';') == NULL;
}

/* -1 if it is not a function of this file */
static int find(const struct name *word, int count)
{
    for (int i = 0; i < count; i++) {
        if (strcmp(names[i].text, word->text) == 0) {
            return i;
        }
    }
    return -1;
}

int main(void)
{
    int line_count = 0;
    int count = 0;
    int current = -1;           /* the function in which we are */
    int next = 0;

    while (line_count < MAX_LINES
           && fgets(lines[line_count], sizeof lines[0], stdin) != NULL) {
        const char *line = lines[line_count];

        if (begins_function(line) && count < MAX_FUNCTIONS) {
            names[count] = word_before(line, strchr(line, '('));
            count++;
        }
        line_count++;
    }

    for (int i = 0; i < line_count; i++) {
        if (begins_function(lines[i]) && next < count) {
            current = next;
            next++;
            continue;
        }
        if (lines[i][0] == '}') {
            current = -1;
        }
        if (current < 0) {
            continue;
        }
        for (const char *p = strchr(lines[i], '('); p != NULL; p = strchr(p + 1, '(')) {
            struct name word = word_before(lines[i], p);
            int called = find(&word, count);

            if (called >= 0) {
                calls[current][called] = true;
            }
        }
    }

    for (int a = 0; a < count; a++) {
        const char *between = " ";

        printf("%s:", names[a].text);
        for (int b = 0; b < count; b++) {
            if (calls[a][b]) {
                printf("%s%s", between, names[b].text);
                between = ", ";
            }
        }
        printf("%s\n", between[0] == ' ' ? " -" : "");
    }
    return 0;
}

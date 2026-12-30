#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { LINE = 100 };

struct appointment {
    int minute;
    char text[LINE];
    struct appointment *left;
    struct appointment *right;
};

static bool add(struct appointment **root, int minute, const char *text)
{
    struct appointment **arrow = root;

    while (*arrow != NULL && (*arrow)->minute != minute) {
        arrow = minute < (*arrow)->minute ? &(*arrow)->left : &(*arrow)->right;
    }
    if (*arrow != NULL) {
        printf("%02d:%02d is taken\n", minute / 60, minute % 60);
        return true;
    }

    struct appointment *a = malloc(sizeof *a);

    if (a == NULL) {
        return false;
    }
    a->minute = minute;
    strcpy(a->text, text);
    a->left = NULL;
    a->right = NULL;
    *arrow = a;
    return true;
}

/* Prints all from low to high. Returns how many. */
static int print_range(const struct appointment *a, int low, int high)
{
    int printed = 0;

    if (a == NULL) {
        return 0;
    }
    if (a->minute > low) {
        printed += print_range(a->left, low, high);
    }
    if (a->minute >= low && a->minute <= high) {
        printf("%02d:%02d %s\n", a->minute / 60, a->minute % 60, a->text);
        printed++;
    }
    if (a->minute < high) {
        printed += print_range(a->right, low, high);
    }
    return printed;
}

static void free_all(struct appointment *a)
{
    if (a != NULL) {
        free_all(a->left);
        free_all(a->right);
        free(a);
    }
}

int main(void)
{
    struct appointment *root = NULL;
    char line[LINE] = "";
    bool ok = true;

    while (ok && fgets(line, sizeof line, stdin) != NULL) {
        int h1 = 0;
        int m1 = 0;
        int h2 = 0;
        int m2 = 0;
        int text = 0;

        line[strcspn(line, "\n")] = '\0';
        if (sscanf(line, "add %d:%d %n", &h1, &m1, &text) == 2 && text > 0) {
            ok = add(&root, h1 * 60 + m1, line + text);
        } else if (sscanf(line, "from %d:%d to %d:%d", &h1, &m1, &h2, &m2) == 4) {
            if (print_range(root, h1 * 60 + m1, h2 * 60 + m2) == 0) {
                printf("nothing\n");
            }
        }
    }
    free_all(root);
    return ok ? 0 : 1;
}

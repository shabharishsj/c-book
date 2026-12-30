#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum word {
    VOID, CHAR, SHORT, INT, LONG, SIGNED, UNSIGNED, FLOAT, DOUBLE,
    TYPE_WORDS,                                 /* the number of words above */
    STATIC = TYPE_WORDS, EXTERN, AUTO, REGISTER, TYPEDEF,
    STORAGE_END,
    CONST = STORAGE_END, VOLATILE, ATOMIC,
    WORDS
};

static const char *const words[WORDS] = {
    [VOID] = "void", [CHAR] = "char", [SHORT] = "short", [INT] = "int",
    [LONG] = "long", [SIGNED] = "signed", [UNSIGNED] = "unsigned",
    [FLOAT] = "float", [DOUBLE] = "double",
    [STATIC] = "static", [EXTERN] = "extern", [AUTO] = "auto",
    [REGISTER] = "register", [TYPEDEF] = "typedef",
    [CONST] = "const", [VOLATILE] = "volatile", [ATOMIC] = "_Atomic",
};

static int find_word(const char *text)
{
    for (int i = 0; i < WORDS; i++) {
        if (strcmp(words[i], text) == 0) {
            return i;
        }
    }
    return -1;
}

static int sum(const int *n, int begin, int end)
{
    int total = 0;

    for (int i = begin; i < end; i++) {
        total += n[i];
    }
    return total;
}

/* The usual name of the type, or NULL if the words do not fit together. */
static const char *type_name(const int *n)
{
    int all = sum(n, 0, TYPE_WORDS);
    int signs = n[SIGNED] + n[UNSIGNED];
    bool positive = n[UNSIGNED] == 1;

    if (n[VOID] > 0) {
        return all == 1 ? "void" : NULL;
    }
    if (n[FLOAT] > 0) {
        return all == 1 ? "float" : NULL;
    }
    if (n[DOUBLE] > 0) {
        if (all == 2 && n[LONG] == 1) {
            return "long double";
        }
        return all == 1 ? "double" : NULL;
    }
    if (signs > 1) {
        return NULL;
    }
    if (n[CHAR] > 0) {
        if (n[CHAR] > 1 || all != 1 + signs) {
            return NULL;
        }
        return signs == 0 ? "char" : positive ? "unsigned char" : "signed char";
    }
    if (n[INT] > 1 || n[SHORT] > 1 || n[LONG] > 2 || (n[SHORT] > 0 && n[LONG] > 0)) {
        return NULL;
    }
    if (n[SHORT] == 1) {
        return positive ? "unsigned short" : "short";
    }
    if (n[LONG] == 2) {
        return positive ? "unsigned long long" : "long long";
    }
    if (n[LONG] == 1) {
        return positive ? "unsigned long" : "long";
    }
    return positive ? "unsigned int" : "int";
}

static const char *check(char *line)
{
    int n[WORDS] = {0};

    for (char *word = strtok(line, " "); word != NULL; word = strtok(NULL, " ")) {
        int found = find_word(word);

        if (found < 0) {
            return "unknown word";
        }
        n[found]++;
    }
    if (sum(n, STATIC, STORAGE_END) > 1) {
        return "two storage classes";
    }
    if (sum(n, 0, TYPE_WORDS) == 0) {
        return "no type";
    }

    const char *name = type_name(n);

    return name != NULL ? name : "wrong type";
}

int main(void)
{
    char line[100] = "";

    while (fgets(line, sizeof line, stdin) != NULL) {
        line[strcspn(line, "\n")] = '\0';
        printf("%s\n", check(line));
    }
    return 0;
}

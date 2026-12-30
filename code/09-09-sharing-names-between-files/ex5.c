#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { ENTRIES = 100, NAME = 32 };
enum kind { KIND_PUBLIC, KIND_PRIVATE, KIND_USE, KIND_COUNT };

struct entry {
    enum kind kind;
    char name[NAME];
    char file[NAME];
};

static struct entry entries[ENTRIES];
static int entry_count;

static bool read_all(void)
{
    static const char *const words[KIND_COUNT] = {
        [KIND_PUBLIC] = "public", [KIND_PRIVATE] = "private", [KIND_USE] = "use"
    };
    char word[NAME] = "";
    char name[NAME] = "";
    char file[NAME] = "?";

    while (entry_count < ENTRIES && scanf("%31s %31s", word, name) == 2) {
        int kind = 0;

        if (strcmp(word, "file") == 0) {
            strcpy(file, name);
            continue;
        }
        while (kind < KIND_COUNT && strcmp(words[kind], word) != 0) {
            kind++;
        }
        if (kind == KIND_COUNT) {
            return false;
        }
        entries[entry_count].kind = (enum kind)kind;
        strcpy(entries[entry_count].name, name);
        strcpy(entries[entry_count].file, file);
        entry_count++;
    }
    return true;
}

/* file may be NULL: then in any file. Hands back the first one, or NULL. */
static const struct entry *find(enum kind kind, const char *name, const char *file)
{
    for (int i = 0; i < entry_count; i++) {
        const struct entry *e = &entries[i];

        if (e->kind == kind && strcmp(e->name, name) == 0
            && (file == NULL || strcmp(e->file, file) == 0)) {
            return e;
        }
    }
    return NULL;
}

int main(void)
{
    bool ok = read_all();

    for (int i = 0; i < entry_count; i++) {
        const struct entry *e = &entries[i];

        if (e->kind == KIND_PUBLIC && find(KIND_PUBLIC, e->name, NULL) != e) {
            printf("%s: defined twice\n", e->name);
            ok = false;
        }
    }
    for (int i = 0; i < entry_count; i++) {
        const struct entry *e = &entries[i];

        if (e->kind != KIND_USE) {
            continue;
        }

        const struct entry *target = find(KIND_PRIVATE, e->name, e->file);

        if (target == NULL) {
            target = find(KIND_PUBLIC, e->name, NULL);
        }
        printf("%s: %s -> %s\n", e->file, e->name,
               target != NULL ? target->file : "undefined");
        ok = ok && target != NULL;
    }
    return ok ? 0 : 1;
}

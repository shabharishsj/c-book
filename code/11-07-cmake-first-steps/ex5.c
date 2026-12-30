#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define MAX_PROGRAMS 20
#define MAX_FILES 20

struct program {
    char line[300];                     /* the pointers lead into it */
    const char *name;
    const char *files[MAX_FILES];
    int file_count;
};

static bool ends_in_c(const char *name)
{
    size_t length = strlen(name);

    return length > 2 && strcmp(name + length - 2, ".c") == 0;
}

/* Takes program->line apart. false after an error message. */
static bool parse(struct program *program)
{
    const char *command = strtok(program->line, " ()\n");

    if (strcmp(command, "add_executable") != 0) {
        fprintf(stderr, "Unknown command \"%s\"\n", command);
        return false;
    }
    program->name = strtok(NULL, " ()\n");
    if (program->name == NULL) {
        fprintf(stderr, "add_executable needs a name\n");
        return false;
    }
    for (const char *file = strtok(NULL, " ()\n");
         file != NULL && program->file_count < MAX_FILES;
         file = strtok(NULL, " ()\n")) {
        if (!ends_in_c(file)) {
            fprintf(stderr, "Not a C file: %s\n", file);
            return false;
        }
        program->files[program->file_count] = file;
        program->file_count++;
    }
    return true;
}

static void write_makefile(const struct program *programs, int count)
{
    printf("all:");
    for (int i = 0; i < count; i++) {
        printf(" %s", programs[i].name);
    }
    printf("\n\n");
    for (int i = 0; i < count; i++) {
        printf("%s:", programs[i].name);
        for (int k = 0; k < programs[i].file_count; k++) {
            const char *file = programs[i].files[k];

            printf(" %.*s.o", (int)strlen(file) - 2, file);
        }
        printf("\n\t$(CC) $^ -o $@\n\n");
    }
    printf("%%.o: %%.c\n\t$(CC) $(CFLAGS) -c $< -o $@\n");
}

int main(void)
{
    static struct program programs[MAX_PROGRAMS];
    char line[300] = "";
    int count = 0;

    while (count < MAX_PROGRAMS && fgets(line, sizeof line, stdin) != NULL) {
        if (line[strspn(line, " ()\n")] == '\0') {
            continue;                           /* an empty line */
        }
        strcpy(programs[count].line, line);
        if (!parse(&programs[count])) {
            return 1;
        }
        count++;
    }
    write_makefile(programs, count);
    return 0;
}

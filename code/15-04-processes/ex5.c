#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

enum { WORDS = 20, LINE = 1000 };

static int run(char *argv[])
{
    int status = 0;

    fflush(stdout);

    pid_t child = fork();

    if (child == -1) {
        perror("fork");
        return -1;
    }
    if (child == 0) {
        execvp(argv[0], argv);
        fprintf(stderr, "%s: %s\n", argv[0], strerror(errno));
        _exit(127);
    }
    while (waitpid(child, &status, 0) == -1) {
        if (errno != EINTR) {
            perror("waitpid");
            return -1;
        }
    }
    return WIFEXITED(status) ? WEXITSTATUS(status) : 128 + WTERMSIG(status);
}

/* Must run in the shell itself: a child would only change its own folder. */
static void change_folder(const char *name)
{
    if (name == NULL) {
        printf("cd: which folder?\n");
    } else if (chdir(name) == -1) {
        printf("cd: %s: %s\n", name, strerror(errno));
    }
}

/* false: end the shell */
static bool execute(char *line)
{
    char *words[WORDS + 1] = {NULL};
    int count = 0;

    for (char *w = strtok(line, " \n"); w != NULL && count < WORDS; w = strtok(NULL, " \n")) {
        words[count] = w;
        count++;
    }
    if (count == 0) {
        return true;
    }
    if (strcmp(words[0], "exit") == 0) {
        return false;
    }
    if (strcmp(words[0], "cd") == 0) {
        change_folder(words[1]);
        return true;
    }

    int result = run(words);

    if (result != 0) {
        printf("[%d]\n", result);
    }
    return true;
}

int main(void)
{
    char line[LINE];

    do {
        printf("$ ");
        fflush(stdout);
    } while (fgets(line, sizeof line, stdin) != NULL && execute(line));
    return 0;
}

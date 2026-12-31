#include <stdio.h>

struct job {
    const char *name;
    int work;
    int deadline;
};

enum { COUNT = 3 };

static const struct job jobs[COUNT] = {
    {"motor", 2, 10}, {"radio", 8, 20}, {"lamp", 3, 15}
};

int main(void)
{
    for (int i = 0; i < COUNT; i++) {
        int response = 0;

        for (int k = 0; k < COUNT; k++) {
            response += jobs[k].work;
        }
        printf("%s %d of %d %s\n", jobs[i].name, response, jobs[i].deadline,
               response <= jobs[i].deadline ? "ok" : "LATE");
    }
    return 0;
}

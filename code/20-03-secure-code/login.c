/* BROKEN - do not copy */
#include <stdio.h>

struct session {
    char name[8];
    char is_technician;         /* 0: no, everything else: yes */
};

static void read_name(struct session *s)
{
    char *p = s->name;
    int c = getchar();

    while (c != '\n' && c != EOF) {
        *p++ = (char)c;
        c = getchar();
    }
    *p = '\0';
}

int main(void)
{
    for (int i = 0; i < 2; i++) {
        struct session s = {.is_technician = 0};

        printf("name: ");
        read_name(&s);
        printf("%s\n", s.is_technician ? "welcome, technician" : "welcome, user");
    }
    return 0;
}

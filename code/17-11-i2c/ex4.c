#include <stdbool.h>
#include <stdio.h>
#include <string.h>

struct decoder {
    bool active;
    bool address;                               /* the present byte is one */
    int bits;
    unsigned int byte;
};

static void mark(const struct decoder *d)
{
    if (d->bits >= 2) {
        printf(" ?");
    }
}

static void start(struct decoder *d)
{
    if (d->active) {
        mark(d);
        printf(" S");
    } else {
        printf("S");
    }
    *d = (struct decoder){.active = true, .address = true};
}

static void stop(struct decoder *d)
{
    if (d->active) {
        mark(d);
        printf(" P\n");
    }
    d->active = false;
}

static void rising(struct decoder *d, unsigned int sda)
{
    if (!d->active) {
        return;
    }
    if (d->bits < 8) {
        d->byte = d->byte << 1 | sda;
        d->bits++;
        return;
    }
    if (d->address) {
        printf(" %02X %c", d->byte >> 1, d->byte & 1 ? 'R' : 'W');
    } else {
        printf(" %02X", d->byte);
    }
    printf(" %c", sda ? '-' : '+');
    d->address = false;
    d->bits = 0;
    d->byte = 0;
}

int main(void)
{
    struct decoder d = {0};
    char line[20];
    int number = 0;
    int scl = 1;
    int sda = 1;

    while (fgets(line, sizeof line, stdin) != NULL) {
        number++;
        line[strcspn(line, "\n")] = '\0';
        if (strlen(line) != 2 || strspn(line, "01") != 2) {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }

        int new_scl = line[0] - '0';
        int new_sda = line[1] - '0';

        if (scl == 1 && new_scl == 1 && sda == 1 && new_sda == 0) {
            start(&d);
        } else if (scl == 1 && new_scl == 1 && sda == 0 && new_sda == 1) {
            stop(&d);
        } else if (scl == 0 && new_scl == 1) {
            rising(&d, (unsigned)new_sda);
        }
        scl = new_scl;
        sda = new_sda;
    }
    if (d.active) {
        printf(" ...\n");
    }
    return 0;
}

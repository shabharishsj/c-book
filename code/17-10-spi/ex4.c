#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { MOST = 64 };

struct message {
    unsigned int out[MOST];
    unsigned int in[MOST];
    int bytes;
    int bits;
    unsigned int out_now;
    unsigned int in_now;
};

static void add_bit(struct message *m, unsigned int mosi, unsigned int miso)
{
    m->out_now = (m->out_now << 1 | mosi) & 0xFF;
    m->in_now = (m->in_now << 1 | miso) & 0xFF;
    m->bits++;
    if (m->bits == 8) {
        if (m->bytes < MOST) {
            m->out[m->bytes] = m->out_now;
            m->in[m->bytes] = m->in_now;
            m->bytes++;
        }
        m->bits = 0;
    }
}

static void print_message(const struct message *m)
{
    if (m->bytes == 0) {
        printf("empty");
    } else {
        for (int i = 0; i < m->bytes; i++) {
            printf("%02X ", m->out[i]);
        }
        printf("->");
        for (int i = 0; i < m->bytes; i++) {
            printf(" %02X", m->in[i]);
        }
    }
    if (m->bits > 0) {
        printf(" (%d bits left over)", m->bits);
    }
    printf("\n");
}

int main(int argc, char *argv[])
{
    struct message m = {0};
    char line[20];
    int number = 0;
    int cs = 1;
    int sck = 0;

    if (argc != 2 || strlen(argv[1]) != 1 || argv[1][0] < '0' || argv[1][0] > '3') {
        fprintf(stderr, "Usage: ex4 MODE\n");
        return 2;
    }

    int mode = argv[1][0] - '0';
    int reading = mode == 0 || mode == 3;       /* the level after the right edge */

    sck = mode >= 2;
    while (fgets(line, sizeof line, stdin) != NULL) {
        number++;
        line[strcspn(line, "\n")] = '\0';
        if (strlen(line) != 4 || strspn(line, "01") != 4) {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }

        int new_cs = line[0] - '0';
        int new_sck = line[1] - '0';

        if (cs == 1 && new_cs == 0) {
            m = (struct message){0};
        } else if (cs == 0 && new_cs == 1) {
            print_message(&m);
        } else if (new_cs == 0 && new_sck != sck && new_sck == reading) {
            add_bit(&m, (unsigned)(line[2] - '0'), (unsigned)(line[3] - '0'));
        }
        cs = new_cs;
        sck = new_sck;
    }
    return 0;
}

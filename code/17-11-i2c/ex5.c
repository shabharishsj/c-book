#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { REGISTERS = 16 };

enum state { IDLE, ADDRESS, RECEIVE, GIVE_ACK, SEND, WAIT_ACK };

struct slave {
    unsigned int address;
    unsigned int registers[REGISTERS];
    unsigned int place;
    enum state state;
    enum state after_ack;
    bool expects_place;                         /* the next byte is a number */
    int bits;
    unsigned int byte;
    int sda;                                    /* 0: we pull */
    int master_ack;
};

static void send_bit(struct slave *s)
{
    s->sda = s->registers[s->place] >> (7 - s->bits) & 1;
}

static void begin(struct slave *s, enum state state)
{
    s->state = state;
    s->bits = 0;
    s->byte = 0;
    s->sda = 1;
    if (state == SEND) {
        send_bit(s);
    }
}

static void rising(struct slave *s, int sda)
{
    if (s->state == ADDRESS || s->state == RECEIVE) {
        s->byte = s->byte << 1 | (unsigned)sda;
        s->bits++;
    } else if (s->state == SEND) {
        s->bits++;
    } else if (s->state == WAIT_ACK) {
        s->master_ack = sda;
    }
}

/* A whole byte is there. */
static void received(struct slave *s)
{
    s->after_ack = RECEIVE;
    if (s->state == ADDRESS) {
        if (s->byte >> 1 != s->address) {
            begin(s, IDLE);
            return;
        }
        s->after_ack = s->byte & 1 ? SEND : RECEIVE;
        s->expects_place = true;
    } else if (s->expects_place) {
        s->place = s->byte % REGISTERS;
        s->expects_place = false;
    } else {
        s->registers[s->place] = s->byte;
        s->place = (s->place + 1) % REGISTERS;
    }
    s->state = GIVE_ACK;
    s->sda = 0;
}

static void falling(struct slave *s)
{
    switch (s->state) {
    case ADDRESS:
    case RECEIVE:
        if (s->bits == 8) {
            received(s);
        }
        break;
    case GIVE_ACK:
        begin(s, s->after_ack);
        break;
    case SEND:
        if (s->bits == 8) {
            s->place = (s->place + 1) % REGISTERS;
            begin(s, WAIT_ACK);
        } else if (s->bits > 0) {
            send_bit(s);
        }
        break;
    case WAIT_ACK:
        begin(s, s->master_ack == 0 ? SEND : IDLE);
        break;
    case IDLE:
        break;
    }
}

int main(int argc, char *argv[])
{
    struct slave s = {.sda = 1};
    char line[20];
    char *end = NULL;
    unsigned long address = argc == 2 ? strtoul(argv[1], &end, 16) : 0;
    int number = 0;
    int scl = 1;
    int sda = 1;

    if (argc != 2 || end == argv[1] || *end != '\0' || address < 0x08 || address > 0x77) {
        fprintf(stderr, "Usage: ex5 ADDRESS\n");
        return 2;
    }
    s.address = (unsigned int)address;
    for (unsigned int i = 0; i < REGISTERS; i++) {
        s.registers[i] = i * 17;
    }
    while (fgets(line, sizeof line, stdin) != NULL) {
        number++;
        line[strcspn(line, "\n")] = '\0';
        if (strlen(line) != 2 || strspn(line, "01") != 2) {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }

        int new_scl = line[0] - '0';
        int master = line[1] - '0';

        if (scl == 1 && new_scl == 0) {
            falling(&s);
        }

        int new_sda = master & s.sda;

        if (scl == 1 && new_scl == 1 && sda != new_sda) {
            begin(&s, new_sda == 0 ? ADDRESS : IDLE);
            new_sda = master;
        } else if (scl == 0 && new_scl == 1) {
            rising(&s, new_sda);
        }
        putchar('0' + new_sda);
        scl = new_scl;
        sda = new_sda;
    }
    printf("\n");
    for (int i = 0; i < REGISTERS; i++) {
        printf("%s%02X", i == 0 ? "" : " ", s.registers[i]);
    }
    printf("\n");
    return 0;
}

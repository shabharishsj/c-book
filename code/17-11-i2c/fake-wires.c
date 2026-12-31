#include "fake-wires.h"
#include "wires.h"

int fake_slowness;
int fake_stuck_bits;

static bool master_scl = true;
static bool master_sda = true;
static bool slave_sda = true;                   /* false: the slave pulls */
static int hold;                                /* so long, it holds SCL */

static bool before_scl = true;
static bool before_sda = true;
static bool active;                             /* between start and stop */
static bool reading;                            /* the master wants to read */
static bool first;                              /* the address byte */
static int bits;
static unsigned int byte;
static unsigned int answer;

static void put_answer_bit(void)
{
    slave_sda = (answer >> (7 - bits) & 1) != 0;
}

/* SCL has fallen: now SDA may change. */
static void falling(void)
{
    bits++;
    if (bits == 8) {                            /* the ninth beat follows */
        bool mine = !first || byte >> 1 == 0x20;

        if (first) {
            reading = byte & 1;
            active = mine;
        }
        slave_sda = !(mine && (first || !reading));     /* ACK */
    } else if (bits == 9) {
        bits = 0;
        byte = 0;
        if (!first) {
            answer++;
        }
        first = false;
        slave_sda = true;
        hold = fake_slowness;
        if (reading && active) {
            put_answer_bit();
        }
    } else if (reading && !first) {
        put_answer_bit();
    }
}

static void look(void)
{
    bool now_scl = scl_is_high();
    bool now_sda = sda_is_high();

    if (before_scl && now_scl && before_sda && !now_sda) {      /* start */
        active = true;
        first = true;
        reading = false;
        bits = -1;
        byte = 0;
        answer = 0xA5;
    } else if (before_scl && now_scl && !before_sda && now_sda) {   /* stop */
        active = false;
        slave_sda = true;
    } else if (!before_scl && now_scl) {
        if (active && bits < 8) {
            byte = (byte << 1 | now_sda) & 0xFF;
            if (reading && !first) {
                byte = 0;
            }
        }
    } else if (before_scl && !now_scl) {
        if (fake_stuck_bits > 0) {
            fake_stuck_bits--;
        }
        if (active) {
            falling();
        }
    }
    before_scl = now_scl;
    before_sda = now_sda;
}

void scl(bool high)
{
    master_scl = high;
    look();
}

void sda(bool high)
{
    master_sda = high;
    look();
}

bool scl_is_high(void)
{
    return master_scl && hold == 0;             /* all must have let go */
}

bool sda_is_high(void)
{
    return master_sda && slave_sda && fake_stuck_bits == 0;
}

void wires_wait(void)
{
    if (hold > 0 && master_scl) {
        hold--;
    }
    look();
}

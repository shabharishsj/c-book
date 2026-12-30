struct clock {
    int hour;
    int minute;
};

int minutes_per_day = 24 * 60;

void clock_forward(struct clock *c, int minutes);
void clock_print(const struct clock c);

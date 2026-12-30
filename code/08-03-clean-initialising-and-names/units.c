struct metres { double value; };
struct seconds { double value; };

static double speed(struct metres way, struct seconds time)
{
    return way.value / time.value;
}

int main(void)
{
    struct metres way = {100};
    struct seconds time = {9.58};

    return speed(time, way) > 10;
}

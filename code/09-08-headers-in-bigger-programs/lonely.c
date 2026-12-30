void light_on(struct lamp *l);

struct lamp {
    int brightness;
};

int main(void)
{
    struct lamp l = {5};

    light_on(&l);
    return 0;
}

void light_on(struct lamp *l)
{
    l->brightness = 100;
}

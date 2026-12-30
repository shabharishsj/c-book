struct point {
    int x;
    int y;
};

int add(int a, int b)
{
    return a + b;
}

int get_y(const struct point *p)
{
    return p->y;
}

void count(void);

__attribute__((interrupt)) void marked(void)
{
    count();
}

void plain(void)
{
    count();
}

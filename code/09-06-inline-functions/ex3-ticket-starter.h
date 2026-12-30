inline int next_ticket(void)
{
    static int number = 0;

    number++;
    return number;
}

int days(int quarter)
{
    switch (quarter) {
    case 1:
        return 90;
    case 2:
        return 91;
    case 3:
    case 4:
        return 92;
    default:
        __builtin_unreachable();
    }
}

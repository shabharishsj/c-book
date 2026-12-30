struct record {
    char bytes[200];
};

void copy_record(struct record *to, const struct record *from)
{
    *to = *from;
}

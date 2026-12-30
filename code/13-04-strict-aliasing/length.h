struct header { int length; };
struct message { int length; int code; };

int lengthen(struct header *h, struct message *m);

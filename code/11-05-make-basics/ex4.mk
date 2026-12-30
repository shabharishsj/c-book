CC = gcc
CFLAGS = -std=c17 -Wall -Wextra -Wpedantic -g
OBJECTS = ex4.o ex4-power.o

.PHONY: all clean

all: ex4

ex4: $(OBJECTS)
	$(CC) $(OBJECTS) -o ex4

ex4.o: ex4.c ex4-power.h
	$(CC) $(CFLAGS) -c ex4.c

ex4-power.o: ex4-power.c ex4-power.h
	$(CC) $(CFLAGS) -c ex4-power.c

clean:
	rm -f ex4 $(OBJECTS)

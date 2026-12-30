CC = gcc
CFLAGS = -std=c17 -Wall -Wextra -g
OBJECTS = trip.o clock.o

.PHONY: all clean

all: trip

trip: $(OBJECTS)
	$(CC) $(OBJECTS) -o trip

trip.o: trip.c clock.h
	$(CC) $(CFLAGS) -c trip.c

clock.o: clock.c clock.h
	$(CC) $(CFLAGS) -c clock.c

clean:
	rm -f trip $(OBJECTS)

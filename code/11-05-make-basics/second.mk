trip: trip.o clock.o
	gcc trip.o clock.o -o trip

trip.o: trip.c clock.h
	gcc -std=c17 -Wall -Wextra -c trip.c

clock.o: clock.c clock.h
	gcc -std=c17 -Wall -Wextra -c clock.c

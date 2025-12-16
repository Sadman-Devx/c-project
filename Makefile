CC = gcc
CFLAGS = -Wall -Wextra -std=gnu11
OBJS = main.o events.o

all: event_manager

event_manager: $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS)

main.o: main.c events.h
	$(CC) $(CFLAGS) -c main.c

events.o: events.c events.h
	$(CC) $(CFLAGS) -c events.c

clean:
	rm -f *.o event_manager events.tmp bookings.tmp

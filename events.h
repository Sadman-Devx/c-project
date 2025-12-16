#ifndef EVENTS_H
#define EVENTS_H

#include <stdbool.h>

#define EVENT_FILE "events.csv"
#define BOOKING_FILE "bookings.csv"
#define MAX_STR 256

typedef struct {
    int id;
    char name[100];
    char date[32];
    char time[32];
    char location[128];
    int capacity;
    int booked;
} Event;

typedef struct {
    char booking_id[64];
    int event_id;
    char fullname[100];
    char email[100];
    char phone[32];
} Booking;

/* Event operations */
bool ensure_files_exist(void);
int add_event(const Event *e);
int list_events(Event events[], int max);
int find_event_by_id(int id, Event *out);
int update_event_booked(int event_id, int delta); /* delta = +1 or -1 */

/* Booking operations */
char *generate_booking_id(char *buf, size_t bufsize);
int add_booking(const Booking *b);
int find_booking_by_id(const char *booking_id, Booking *out);
int cancel_booking_by_id(const char *booking_id);

#endif // EVENTS_H

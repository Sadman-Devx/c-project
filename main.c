#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "events.h"

#define MAX_EVENTS 256
#define COLOR_RESET "\x1b[0m"
#define COLOR_CYAN  "\x1b[36m"
#define COLOR_GREEN "\x1b[32m"
#define COLOR_YELLOW "\x1b[33m"
#define COLOR_RED   "\x1b[31m"

static void pause_anykey(void) {
    printf("Press Enter to continue...");
    getchar();
}

static void clear_stdin(void) {
    int c;
    while ((c = getchar()) != '\n' && c != EOF) {}
}

static void read_line(char *buf, size_t n) {
    if (!fgets(buf, n, stdin)) { buf[0] = '\0'; return; }
    size_t l = strlen(buf);
    if (l && buf[l-1] == '\n') buf[l-1] = '\0';
}

static void print_events_table(Event evs[], int n) {
    printf("%s%-4s %-20s %-10s %-6s %-8s %s\n%s",
           COLOR_CYAN, "ID", "Name", "Date", "Time", "Booked", "Location", COLOR_RESET);
    for (int i=0;i<n;i++) {
        printf("%-4d %-20.20s %-10.10s %-6.6s %3d/%-3d %-20.20s\n",
               evs[i].id, evs[i].name, evs[i].date, evs[i].time, evs[i].booked, evs[i].capacity, evs[i].location);
    }
}

static void action_list_events(void) {
    Event evs[MAX_EVENTS];
    int n = list_events(evs, MAX_EVENTS);
    if (n == 0) {
        printf("No events found.\n");
        return;
    }
    print_events_table(evs, n);
}

static void action_add_event(void) {
    Event e = {0};
    printf("Event name: ");
    read_line(e.name, sizeof(e.name));
    printf("Date (YYYY-MM-DD): ");
    read_line(e.date, sizeof(e.date));
    printf("Time (HH:MM): ");
    read_line(e.time, sizeof(e.time));
    printf("Location: ");
    read_line(e.location, sizeof(e.location));
    printf("Capacity (number): ");
    char buf[32];
    read_line(buf, sizeof(buf));
    e.capacity = atoi(buf);
    e.booked = 0;
    int id = add_event(&e);
    if (id > 0) {
        printf("%sEvent created with ID %d%s\n", COLOR_GREEN, id, COLOR_RESET);
    } else {
        printf("%sFailed to create event%s\n", COLOR_RED, COLOR_RESET);
    }
}

static void action_book_event(void) {
    Event evs[MAX_EVENTS];
    int n = list_events(evs, MAX_EVENTS);
    if (n == 0) { printf("No events available.\n"); return; }
    print_events_table(evs, n);
    printf("Enter event ID to book: ");
    char buf[32];
    read_line(buf, sizeof(buf));
    int id = atoi(buf);
    Event ev;
    if (find_event_by_id(id, &ev) != 0) {
        printf("Event not found.\n"); return;
    }
    if (ev.booked >= ev.capacity) {
        printf("%sEvent is fully booked%s\n", COLOR_YELLOW, COLOR_RESET); return;
    }
    Booking b = {0};
    b.event_id = id;
    printf("Full name: ");
    read_line(b.fullname, sizeof(b.fullname));
    printf("Email: ");
    read_line(b.email, sizeof(b.email));
    printf("Phone: ");
    read_line(b.phone, sizeof(b.phone));
    generate_booking_id(b.booking_id, sizeof(b.booking_id));
    int r = add_booking(&b);
    if (r == 0) {
        printf("%sBooking confirmed! ID: %s%s\n", COLOR_GREEN, b.booking_id, COLOR_RESET);
    } else if (r == -2) {
        printf("%sCannot book: event full%s\n", COLOR_YELLOW, COLOR_RESET);
    } else {
        printf("%sFailed to book event%s\n", COLOR_RED, COLOR_RESET);
    }
}

static void action_view_bookings(void) {
    FILE *f = fopen(BOOKING_FILE, "r");
    if (!f) { printf("No bookings.\n"); return; }
    char line[512];
    fgets(line, sizeof(line), f);
    printf("%s%-18s %-6s %-20s %-20s %s\n%s",
           COLOR_CYAN, "BookingID", "EID", "Full Name", "Email", "Phone", COLOR_RESET);
    while (fgets(line, sizeof(line), f)) {
        char cols[6][MAX_STR];
        int col = 0;
        const char *p = line;
        int pos = 0;
        while (*p && col < 6) {
            pos = 0;
            while (*p && *p != ',' && *p != '\n' && pos < MAX_STR-1) {
                cols[col][pos++] = *p++;
            }
            cols[col][pos] = '\0';
            if (*p == ',') p++;
            col++;
        }
        printf("%-18s %-6s %-20.20s %-20.20s %-12.12s\n", cols[0], cols[1], cols[2], cols[3], cols[4]);
    }
    fclose(f);
}

static void action_cancel_booking(void) {
    printf("Enter booking ID to cancel: ");
    char id[64];
    read_line(id, sizeof(id));
    int r = cancel_booking_by_id(id);
    if (r == 0) {
        printf("%sBooking %s cancelled%s\n", COLOR_GREEN, id, COLOR_RESET);
    } else {
        printf("%sBooking not found or failed%s\n", COLOR_RED, COLOR_RESET);
    }
}

int main(void) {
    ensure_files_exist();
    while (1) {
        printf("\n%s=== Event Manager ===%s\n", COLOR_CYAN, COLOR_RESET);
        printf("%s1)%s List events\n", COLOR_YELLOW, COLOR_RESET);
        printf("%s2)%s Add event\n", COLOR_YELLOW, COLOR_RESET);
        printf("%s3)%s Book event\n", COLOR_YELLOW, COLOR_RESET);
        printf("%s4)%s View bookings\n", COLOR_YELLOW, COLOR_RESET);
        printf("%s5)%s Cancel booking\n", COLOR_YELLOW, COLOR_RESET);
        printf("%s0)%s Quit\n", COLOR_YELLOW, COLOR_RESET);
        printf("Choose: ");
        char choice[8];
        read_line(choice, sizeof(choice));
        if (strcmp(choice,"1")==0) { action_list_events(); pause_anykey(); }
        else if (strcmp(choice,"2")==0) { action_add_event(); pause_anykey(); }
        else if (strcmp(choice,"3")==0) { action_book_event(); pause_anykey(); }
        else if (strcmp(choice,"4")==0) { action_view_bookings(); pause_anykey(); }
        else if (strcmp(choice,"5")==0) { action_cancel_booking(); pause_anykey(); }
        else if (strcmp(choice,"0")==0) { printf("Goodbye!\n"); break; }
        else { printf("Invalid option\n"); }
    }
    return 0;
}

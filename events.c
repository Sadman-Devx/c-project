#define _GNU_SOURCE
#include "events.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include <errno.h>

static void trim_newline(char *s) {
    if (!s) return;
    size_t n = strlen(s);
    if (n && s[n-1] == '\n') s[n-1] = '\0';
}

/* Ensure CSV files exist with headers */
bool ensure_files_exist(void) {
    FILE *f = fopen(EVENT_FILE, "r");
    if (!f) {
        f = fopen(EVENT_FILE, "w");
        if (!f) return false;
        fprintf(f, "id,name,date,time,location,capacity,booked\n");
    }
    if (f) fclose(f);

    f = fopen(BOOKING_FILE, "r");
    if (!f) {
        f = fopen(BOOKING_FILE, "w");
        if (!f) return false;
        fprintf(f, "booking_id,event_id,fullname,email,phone\n");
    }
    if (f) fclose(f);
    return true;
}

int add_event(const Event *e) {
    if (!e) return -1;
    FILE *f = fopen(EVENT_FILE, "a");
    if (!f) return -1;
    /* We assume caller sets id (or 0 to auto-assign) */
    int id = e->id;
    if (id == 0) {
        /* compute next id */
        FILE *r = fopen(EVENT_FILE, "r");
        char line[1024];
        int maxid = 0;
        if (r) {
            fgets(line, sizeof(line), r); /* skip header */
            while (fgets(line, sizeof(line), r)) {
                int pid=0;
                sscanf(line, "%d,", &pid);
                if (pid > maxid) maxid = pid;
            }
            fclose(r);
        }
        id = maxid + 1;
    }

    /* Note: fields are not quoted; avoid commas in input for now */
    fprintf(f, "%d,%s,%s,%s,%s,%d,%d\n",
            id,
            e->name,
            e->date,
            e->time,
            e->location,
            e->capacity,
            e->booked);
    fclose(f);
    return id;
}

/* Portable CSV read helper (simple split by comma, not handling quotes) */
static int split_csv(const char *line, char cols[][MAX_STR], int maxcols) {
    int col = 0;
    const char *p = line;
    size_t pos = 0;
    while (*p && col < maxcols) {
        pos = 0;
        while (*p && *p != ',' && *p != '\n' && pos < MAX_STR-1) {
            cols[col][pos++] = *p++;
        }
        cols[col][pos] = '\0';
        if (*p == ',') p++;
        col++;
    }
    return col;
}

int list_events(Event events[], int max) {
    FILE *f = fopen(EVENT_FILE, "r");
    if (!f) return 0;
    char line[1024];
    int count = 0;
    fgets(line, sizeof(line), f); /* skip header */
    while (fgets(line, sizeof(line), f) && count < max) {
        char cols[8][MAX_STR];
        int n = split_csv(line, cols, 8);
        if (n >= 7) {
            Event ev = {0};
            ev.id = atoi(cols[0]);
            strncpy(ev.name, cols[1], sizeof(ev.name)-1);
            strncpy(ev.date, cols[2], sizeof(ev.date)-1);
            strncpy(ev.time, cols[3], sizeof(ev.time)-1);
            strncpy(ev.location, cols[4], sizeof(ev.location)-1);
            ev.capacity = atoi(cols[5]);
            ev.booked = atoi(cols[6]);
            events[count++] = ev;
        }
    }
    fclose(f);
    return count;
}

int find_event_by_id(int id, Event *out) {
    Event arr[256];
    int n = list_events(arr, 256);
    for (int i=0;i<n;i++) {
        if (arr[i].id == id) {
            if (out) *out = arr[i];
            return 0;
        }
    }
    return -1;
}

/* update event's booked count by rewriting file */
int update_event_booked(int event_id, int delta) {
    FILE *f = fopen(EVENT_FILE, "r");
    if (!f) return -1;
    char tmpname[] = "events.tmp";
    FILE *tmp = fopen(tmpname, "w");
    if (!tmp) { fclose(f); return -1; }
    char line[1024];
    if (!fgets(line, sizeof(line), f)) { fclose(f); fclose(tmp); return -1; }
    fprintf(tmp, "%s", line); /* header */
    while (fgets(line, sizeof(line), f)) {
        char cols[8][MAX_STR];
        int n = split_csv(line, cols, 8);
        if (n >= 7) {
            int id = atoi(cols[0]);
            if (id == event_id) {
                int capacity = atoi(cols[5]);
                int booked = atoi(cols[6]);
                booked += delta;
                if (booked < 0) booked = 0;
                if (booked > capacity) {
                    /* cannot exceed capacity; restore and fail */
                    fclose(f); fclose(tmp);
                    remove(tmpname);
                    return -2;
                }
                /* write updated row */
                fprintf(tmp, "%d,%s,%s,%s,%s,%d,%d\n",
                        id, cols[1], cols[2], cols[3], cols[4], capacity, booked);
                continue;
            }
        }
        fprintf(tmp, "%s", line);
    }
    fclose(f); fclose(tmp);
    if (rename(tmpname, EVENT_FILE) != 0) return -1;
    return 0;
}

/* Booking functions */
char *generate_booking_id(char *buf, size_t bufsize) {
    if (!buf) return NULL;
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    snprintf(buf, bufsize, "B%lx%lx", (unsigned long)ts.tv_sec, (unsigned long)(ts.tv_nsec % 1000000));
    return buf;
}

int add_booking(const Booking *b) {
    if (!b) return -1;
    /* check event capacity */
    Event ev;
    if (find_event_by_id(b->event_id, &ev) != 0) return -1;
    if (ev.booked >= ev.capacity) return -2;
    FILE *f = fopen(BOOKING_FILE, "a");
    if (!f) return -1;
    fprintf(f, "%s,%d,%s,%s,%s\n", b->booking_id, b->event_id, b->fullname, b->email, b->phone);
    fclose(f);
    /* update booked count */
    int r = update_event_booked(b->event_id, +1);
    if (r != 0) return -1;
    return 0;
}

int find_booking_by_id(const char *booking_id, Booking *out) {
    FILE *f = fopen(BOOKING_FILE, "r");
    if (!f) return -1;
    char line[512];
    fgets(line, sizeof(line), f); /* skip header */
    while (fgets(line, sizeof(line), f)) {
        char cols[6][MAX_STR];
        int n = split_csv(line, cols, 6);
        if (n >= 5) {
            if (strcmp(cols[0], booking_id) == 0) {
                if (out) {
                    strcpy(out->booking_id, cols[0]);
                    out->event_id = atoi(cols[1]);
                    strncpy(out->fullname, cols[2], sizeof(out->fullname)-1);
                    strncpy(out->email, cols[3], sizeof(out->email)-1);
                    strncpy(out->phone, cols[4], sizeof(out->phone)-1);
                }
                fclose(f);
                return 0;
            }
        }
    }
    fclose(f);
    return -1;
}

int cancel_booking_by_id(const char *booking_id) {
    FILE *f = fopen(BOOKING_FILE, "r");
    if (!f) return -1;
    char tmpname[] = "bookings.tmp";
    FILE *tmp = fopen(tmpname, "w");
    if (!tmp) { fclose(f); return -1; }
    char line[512];
    if (!fgets(line, sizeof(line), f)) { fclose(f); fclose(tmp); return -1; }
    fprintf(tmp, "%s", line); /* header */
    int cancelled = 0;
    while (fgets(line, sizeof(line), f)) {
        char cols[6][MAX_STR];
        int n = split_csv(line, cols, 6);
        if (n >= 5) {
            if (strcmp(cols[0], booking_id) == 0) {
                /* found -- update event's booked count */
                int event_id = atoi(cols[1]);
                update_event_booked(event_id, -1);
                cancelled = 1;
                continue; /* skip writing this booking */
            }
        }
        fprintf(tmp, "%s", line);
    }
    fclose(f); fclose(tmp);
    if (rename(tmpname, BOOKING_FILE) != 0) return -1;
    return cancelled ? 0 : -1;
}

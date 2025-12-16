# Event Manager — upgraded

Quick start:
1. Build: `make`
2. Run: `./event_manager`

Files created/used:
- events.csv — stores events (id,name,date,time,location,capacity,booked)
- bookings.csv — stores bookings (booking_id,event_id,name,email,phone)

Features:
- Add/list events
- Book events with capacity checks
- View and cancel bookings by booking ID
- Colorized terminal UI

Notes:
- This is a simple CSV-based storage. Avoid commas inside fields for now.
- For a more robust backend, consider SQLite or JSON.

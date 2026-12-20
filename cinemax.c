/* =====================================================================
 *   CINEMAX - MOVIE TICKET BOOKING SYSTEM            C Programming CBP
 *   C. Pavan Sri Vaibhav (26071F0006)
 *
 *   ONE C source file, two ways to run it:
 *     1. Terminal program :  gcc cinemax.c -o cinemax   then  ./cinemax
 *     2. Website          :  the same C code compiled to WebAssembly
 *                            (build.sh); index.html only draws the
 *                            screen and calls the C functions below.
 *
 *   C topics used: #define, structures, 2D arrays, arrays of structures,
 *   pointers, strings, functions, loops, switch-case, file handling.
 * ===================================================================== */

#define ROWS 8
#define COLS 10
#define NUM_SHOWS 6
#define MAX_BOOKINGS 500
#define MAX_SEATS_PER_BOOKING 10
#define GST_PERCENT 18
#define CANCEL_PERCENT 10
#define DATA_FILE "bookings.dat"
#define NULL_PTR ((void *)0)

/* ------------------------------ Structures ------------------------------ */
struct Show {
    char movie[40];
    char language[12];
    char time[12];
    char seats[ROWS][COLS];        /* 'O' = available, 'X' = booked */
};

struct Booking {
    int  id;                       /* 1001, 1002, ...                */
    int  showIndex;
    char name[40];
    char phone[12];
    int  count;                    /* number of seats                */
    int  row[MAX_SEATS_PER_BOOKING];
    int  col[MAX_SEATS_PER_BOOKING];
    int  subtotal;                 /* amounts are stored in paise    */
    int  gst;
    int  total;
    int  active;                   /* 1 = booked, 0 = cancelled      */
    int  cancelCharge;
    int  refund;
    char bookedAt[32];
};

struct Store {                     /* everything saved in bookings.dat */
    int bookingCount;
    int nextId;
    struct Booking bookings[MAX_BOOKINGS];
};

/* ------------------------------ Global data ----------------------------- */
struct Show shows[NUM_SHOWS] = {
    {"Kalki 2898 AD", "Telugu",  "02:30 PM", {{0}}},
    {"Kalki 2898 AD", "Telugu",  "07:00 PM", {{0}}},
    {"Stree 2",       "Hindi",   "03:15 PM", {{0}}},
    {"Stree 2",       "Hindi",   "08:15 PM", {{0}}},
    {"Interstellar",  "English", "04:00 PM", {{0}}},
    {"Interstellar",  "English", "09:30 PM", {{0}}}
};

struct Store store;                /* filled by loadData() or resetAll() */

/* --------------------------- Small string helpers ----------------------- */
int strLength(const char *s) {
    int n = 0;
    while (s[n] != '\0') n++;
    return n;
}

void strCopy(char *dest, const char *src, int size) {
    int i = 0;
    while (src[i] != '\0' && i < size - 1) {
        dest[i] = src[i];
        i++;
    }
    dest[i] = '\0';
}

int strEqual(const char *a, const char *b) {
    int i = 0;
    while (a[i] != '\0' && a[i] == b[i]) i++;
    return a[i] == b[i];
}

int isDigit(char c)  { return c >= '0' && c <= '9'; }
char toUpper(char c) { return (c >= 'a' && c <= 'z') ? (char)(c - 32) : c; }

/* -------------------------------- Pricing ------------------------------- */
const char *seatClass(int row) {
    if (row < 3) return "Silver";          /* rows A-C */
    if (row < 6) return "Gold";            /* rows D-F */
    return "Platinum";                     /* rows G-H */
}

int seatPrice(int row) {                   /* in rupees */
    if (row < 3) return 150;
    if (row < 6) return 200;
    return 300;
}

/* subtotal, GST and total in paise (1 rupee = 100 paise) */
void calculateBill(const int rows[], int count, int *subtotal, int *gst, int *total) {
    int sum = 0;
    for (int k = 0; k < count; k++)
        sum += seatPrice(rows[k]) * 100;
    *subtotal = sum;
    *gst = sum * GST_PERCENT / 100;
    *total = *subtotal + *gst;
}

/* ------------------------------ Validation ------------------------------ */
/* Converts text like "D5" into row = 3, col = 4. Returns 1 if valid. */
int parseSeat(const char *text, int *row, int *col) {
    int len = strLength(text);
    if (len < 2 || len > 3) return 0;
    char letter = toUpper(text[0]);
    if (letter < 'A' || letter >= 'A' + ROWS) return 0;
    int number = 0;
    for (int i = 1; i < len; i++) {
        if (!isDigit(text[i])) return 0;
        number = number * 10 + (text[i] - '0');
    }
    if (number < 1 || number > COLS) return 0;
    *row = letter - 'A';
    *col = number - 1;
    return 1;
}

int validPhone(const char *p) {
    if (strLength(p) != 10) return 0;
    for (int i = 0; p[i] != '\0'; i++)
        if (!isDigit(p[i])) return 0;
    return 1;
}

int validName(const char *n) {
    int len = strLength(n), letters = 0;
    for (int i = 0; i < len; i++)
        if (n[i] != ' ') letters++;
    return letters > 0 && len < 40;
}

/* --------------------------- Seat map functions ------------------------- */
/* Rebuilds every show's 2D seat array from the active bookings. */
void rebuildSeats(void) {
    for (int s = 0; s < NUM_SHOWS; s++)
        for (int r = 0; r < ROWS; r++)
            for (int c = 0; c < COLS; c++)
                shows[s].seats[r][c] = 'O';

    for (int i = 0; i < store.bookingCount; i++) {
        struct Booking *b = &store.bookings[i];
        if (!b->active) continue;
        for (int k = 0; k < b->count; k++)
            shows[b->showIndex].seats[b->row[k]][b->col[k]] = 'X';
    }
}

int availableSeats(int s) {
    int count = 0;
    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS; c++)
            if (shows[s].seats[r][c] == 'O') count++;
    return count;
}

/* Checks a list like "A1, D5, H10" for show s.
   Fills rows[] and cols[], returns the seat count, or -1 with a message. */
int validateSeatList(int s, const char *list, int rows[], int cols[], char *error) {
    int count = 0, i = 0;
    char token[8];

    while (list[i] != '\0') {
        while (list[i] == ' ' || list[i] == ',') i++;            /* skip separators */
        if (list[i] == '\0') break;

        int t = 0;
        while (list[i] != '\0' && list[i] != ' ' && list[i] != ',') {
            if (t < 7) token[t++] = toUpper(list[i]);
            i++;
        }
        token[t] = '\0';

        if (count == MAX_SEATS_PER_BOOKING) {
            strCopy(error, "You can book at most 10 seats at once.", 120);
            return -1;
        }
        int r, c;
        if (!parseSeat(token, &r, &c)) {
            strCopy(error, "Invalid seat code. Valid range: A1 to H10.", 120);
            return -1;
        }
        for (int j = 0; j < count; j++) {
            if (rows[j] == r && cols[j] == c) {
                strCopy(error, "Duplicate seat entered twice in the same booking.", 120);
                return -1;
            }
        }
        if (shows[s].seats[r][c] == 'X') {
            strCopy(error, "Seat is already booked for this show.", 120);
            return -1;
        }
        rows[count] = r;
        cols[count] = c;
        count++;
    }
    if (count == 0) {
        strCopy(error, "Please select at least 1 seat.", 120);
        return -1;
    }
    return count;
}

/* --------------------------- Booking functions -------------------------- */
/* Returns a pointer to the new booking, or NULL with an error message. */
struct Booking *bookTickets(int s, const char *seatList, const char *name,
                            const char *phone, const char *when, char *error) {
    int rows[MAX_SEATS_PER_BOOKING], cols[MAX_SEATS_PER_BOOKING];

    if (s < 0 || s >= NUM_SHOWS) { strCopy(error, "Invalid show.", 120); return NULL_PTR; }
    if (store.bookingCount >= MAX_BOOKINGS) { strCopy(error, "Booking limit reached.", 120); return NULL_PTR; }

    int count = validateSeatList(s, seatList, rows, cols, error);
    if (count < 0) return NULL_PTR;
    if (!validName(name))   { strCopy(error, "Customer name cannot be empty.", 120); return NULL_PTR; }
    if (!validPhone(phone)) { strCopy(error, "Phone number must be strictly 10 numeric digits.", 120); return NULL_PTR; }

    struct Booking *b = &store.bookings[store.bookingCount];
    b->id = store.nextId++;
    b->showIndex = s;
    strCopy(b->name, name, sizeof b->name);
    strCopy(b->phone, phone, sizeof b->phone);
    strCopy(b->bookedAt, when, sizeof b->bookedAt);
    b->count = count;
    for (int k = 0; k < count; k++) {
        b->row[k] = rows[k];
        b->col[k] = cols[k];
        shows[s].seats[rows[k]][cols[k]] = 'X';               /* mark booked */
    }
    calculateBill(b->row, count, &b->subtotal, &b->gst, &b->total);
    b->active = 1;
    b->cancelCharge = 0;
    b->refund = 0;
    store.bookingCount++;
    return b;
}

struct Booking *findBooking(int id) {
    for (int i = 0; i < store.bookingCount; i++)
        if (store.bookings[i].id == id)
            return &store.bookings[i];
    return NULL_PTR;
}

/* Cancels a booking: 10% charge, seats become 'O' again. */
int cancelBooking(int id, char *error) {
    struct Booking *b = findBooking(id);
    if (b == NULL_PTR) { strCopy(error, "Booking ID not found.", 120); return 0; }
    if (!b->active)    { strCopy(error, "Booking has already been cancelled.", 120); return 0; }

    for (int k = 0; k < b->count; k++)
        shows[b->showIndex].seats[b->row[k]][b->col[k]] = 'O';
    b->active = 0;
    b->cancelCharge = b->total * CANCEL_PERCENT / 100;
    b->refund = b->total - b->cancelCharge;
    return 1;
}

/* Reads "BK1001" or "1001" into the number 1001. Returns 0 if invalid. */
int parseBookingId(const char *text) {
    int i = 0, id = 0;
    while (text[i] == ' ') i++;
    if (toUpper(text[i]) == 'B' && toUpper(text[i + 1]) == 'K') i += 2;
    if (!isDigit(text[i])) return 0;
    while (isDigit(text[i]) && id < 100000000) id = id * 10 + (text[i++] - '0');
    while (text[i] == ' ') i++;
    return text[i] == '\0' ? id : 0;
}

void resetAll(void) {
    store.bookingCount = 0;
    store.nextId = 1001;
    rebuildSeats();
}

/* Checks data read back from bookings.dat before using it. */
int storeIsValid(void) {
    if (store.bookingCount < 0 || store.bookingCount > MAX_BOOKINGS) return 0;
    if (store.nextId < 1001) return 0;
    for (int i = 0; i < store.bookingCount; i++) {
        struct Booking *b = &store.bookings[i];
        if (b->showIndex < 0 || b->showIndex >= NUM_SHOWS) return 0;
        if (b->count < 1 || b->count > MAX_SEATS_PER_BOOKING) return 0;
        for (int k = 0; k < b->count; k++)
            if (b->row[k] < 0 || b->row[k] >= ROWS || b->col[k] < 0 || b->col[k] >= COLS) return 0;
    }
    return 1;
}

#ifdef __wasm__
/* =====================================================================
 *   WEBSITE INTERFACE (WebAssembly)
 *   index.html writes text into ioBuffer, calls a function below, and
 *   reads the reply (JSON text) back from ioBuffer. bookings.dat is
 *   saved by copying the bytes of `store` into browser storage.
 * ===================================================================== */
#define EXPORT(name) __attribute__((export_name(name)))

char ioBuffer[200000];
int  ioLength;
char input[512];

/* the compiler may call these for struct copies */
void *memcpy(void *d, const void *s, unsigned long n) {
    char *a = d; const char *b = s;
    while (n--) *a++ = *b++;
    return d;
}
void *memset(void *d, int v, unsigned long n) {
    char *a = d;
    while (n--) *a++ = (char)v;
    return d;
}

void out(const char *s)   { while (*s && ioLength < (int)sizeof ioBuffer - 1) ioBuffer[ioLength++] = *s++; }
void outChar(char c)      { if (ioLength < (int)sizeof ioBuffer - 1) ioBuffer[ioLength++] = c; }
void outInt(int v) {
    char tmp[12]; int n = 0;
    if (v < 0) { outChar('-'); v = -v; }
    do { tmp[n++] = (char)('0' + v % 10); v /= 10; } while (v > 0);
    while (n > 0) outChar(tmp[--n]);
}
void outString(const char *s) {               /* JSON string with escapes */
    outChar('"');
    for (; *s; s++) {
        if (*s == '"' || *s == '\\') { outChar('\\'); outChar(*s); }
        else if ((unsigned char)*s < 32) outChar(' ');
        else outChar(*s);
    }
    outChar('"');
}
void outKey(const char *k) { outString(k); outChar(':'); }
int  finish(void)          { ioBuffer[ioLength] = '\0'; return ioLength; }

/* splits the input into lines: line 0, 1, 2 ... */
const char *takeLine(int n, char *dest, int size) {
    int i = 0, line = 0;
    while (line < n && input[i] != '\0') { if (input[i] == '\n') line++; i++; }
    int t = 0;
    while (input[i] != '\0' && input[i] != '\n' && t < size - 1) dest[t++] = input[i++];
    dest[t] = '\0';
    return dest;
}
void readInput(void) { strCopy(input, ioBuffer, sizeof input); ioLength = 0; }

void outError(const char *msg) { ioLength = 0; out("{\"ok\":0,\"error\":"); outString(msg); out("}"); }

void outBooking(struct Booking *b) {
    struct Show *sh = &shows[b->showIndex];
    out("{\"id\":\"BK"); outInt(b->id); out("\",");
    outKey("showId");   outInt(b->showIndex);     outChar(',');
    outKey("movie");    outString(sh->movie);     outChar(',');
    outKey("language"); outString(sh->language);  outChar(',');
    outKey("time");     outString(sh->time);      outChar(',');
    outKey("name");     outString(b->name);       outChar(',');
    outKey("phone");    outString(b->phone);      outChar(',');
    outKey("seats");    outChar('[');
    for (int k = 0; k < b->count; k++) {
        if (k) outChar(',');
        outChar('"'); outChar((char)('A' + b->row[k])); outInt(b->col[k] + 1); outChar('"');
    }
    out("],");
    outKey("basePrice"); outInt(b->subtotal); outChar(',');
    outKey("gst");       outInt(b->gst);      outChar(',');
    outKey("total");     outInt(b->total);    outChar(',');
    outKey("status");    outString(b->active ? "ACTIVE" : "CANCELLED"); outChar(',');
    outKey("cancelCharge"); outInt(b->cancelCharge); outChar(',');
    outKey("refundAmount"); outInt(b->refund);       outChar(',');
    outKey("bookedAt");  outString(b->bookedAt);
    outChar('}');
}

EXPORT("io_buffer")  char *io_buffer(void)  { return ioBuffer; }
EXPORT("io_size")    int   io_size(void)    { return (int)sizeof ioBuffer; }
EXPORT("store_ptr")  char *store_ptr(void)  { return (char *)&store; }
EXPORT("store_size") int   store_size(void) { return (int)sizeof store; }
/* bytes of `store` actually in use (count, nextId and the bookings so far) */
EXPORT("store_used") int   store_used(void) {
    return (int)((char *)&store.bookings[store.bookingCount] - (char *)&store);
}

/* called after bookings.dat bytes were copied into `store` */
EXPORT("api_after_load") int api_after_load(void) {
    if (!storeIsValid()) { resetAll(); return 0; }
    rebuildSeats();
    return store.bookingCount;
}

EXPORT("api_reset") void api_reset(void) { resetAll(); }

/* full state: shows with seat maps, and all bookings (newest first) */
EXPORT("api_state") int api_state(void) {
    ioLength = 0;
    out("{\"shows\":[");
    for (int s = 0; s < NUM_SHOWS; s++) {
        if (s) outChar(',');
        out("{"); outKey("id"); outInt(s); outChar(',');
        outKey("movie"); outString(shows[s].movie); outChar(',');
        outKey("language"); outString(shows[s].language); outChar(',');
        outKey("time"); outString(shows[s].time); outChar(',');
        outKey("left"); outInt(availableSeats(s)); outChar(',');
        outKey("seats"); outChar('"');
        for (int r = 0; r < ROWS; r++)
            for (int c = 0; c < COLS; c++) outChar(shows[s].seats[r][c]);
        out("\"}");
    }
    out("],\"bookings\":[");
    for (int i = store.bookingCount - 1; i >= 0; i--) {
        outBooking(&store.bookings[i]);
        if (i) outChar(',');
    }
    out("]}");
    return finish();
}

/* input: seat list  ->  bill for those seats, or an error */
EXPORT("api_bill") int api_bill(int s) {
    int rows[MAX_SEATS_PER_BOOKING], cols[MAX_SEATS_PER_BOOKING], sub, gst, total;
    char error[120];
    readInput();
    if (s < 0 || s >= NUM_SHOWS) { outError("Invalid show."); return finish(); }
    int count = validateSeatList(s, input, rows, cols, error);
    if (count < 0) { outError(error); return finish(); }
    calculateBill(rows, count, &sub, &gst, &total);
    out("{\"ok\":1,\"seats\":[");
    for (int k = 0; k < count; k++) {
        if (k) outChar(',');
        outChar('"'); outChar((char)('A' + rows[k])); outInt(cols[k] + 1); outChar('"');
    }
    out("],"); outKey("base"); outInt(sub); outChar(',');
    outKey("gst"); outInt(gst); outChar(',');
    outKey("total"); outInt(total); outChar('}');
    return finish();
}

/* input lines: seats, name, phone, date-time */
EXPORT("api_book") int api_book(int s) {
    char seats[200], name[64], phone[32], when[40], error[120];
    readInput();
    takeLine(0, seats, sizeof seats);
    takeLine(1, name, sizeof name);
    takeLine(2, phone, sizeof phone);
    takeLine(3, when, sizeof when);
    struct Booking *b = bookTickets(s, seats, name, phone, when, error);
    if (b == NULL_PTR) { outError(error); return finish(); }
    out("{\"ok\":1,\"booking\":"); outBooking(b); outChar('}');
    return finish();
}

/* input: booking ID -> the booking, with the charge and refund
   that a cancellation would give (used for the cancel preview) */
EXPORT("api_get") int api_get(void) {
    readInput();
    struct Booking *b = findBooking(parseBookingId(input));
    if (b == NULL_PTR) { outError("Booking ID not found."); return finish(); }
    int charge = b->total * CANCEL_PERCENT / 100;
    out("{\"ok\":1,\"booking\":"); outBooking(b); outChar(',');
    outKey("charge"); outInt(charge); outChar(',');
    outKey("refund"); outInt(b->total - charge); outChar('}');
    return finish();
}

/* input: a name or a phone number -> 1 if valid, 0 if not */
EXPORT("api_valid_name")  int api_valid_name(void)  { readInput(); return validName(input); }
EXPORT("api_valid_phone") int api_valid_phone(void) { readInput(); return validPhone(input); }

EXPORT("api_cancel") int api_cancel(void) {
    char error[120];
    readInput();
    int id = parseBookingId(input);
    if (!cancelBooking(id, error)) { outError(error); return finish(); }
    out("{\"ok\":1,\"booking\":"); outBooking(findBooking(id)); outChar('}');
    return finish();
}

/* input: booking ID or 10-digit phone -> matching bookings */
EXPORT("api_find") int api_find(void) {
    char query[40];
    readInput();
    takeLine(0, query, sizeof query);
    int id = parseBookingId(query), first = 1;
    out("{\"ok\":1,\"results\":[");
    for (int i = store.bookingCount - 1; i >= 0; i--) {
        struct Booking *b = &store.bookings[i];
        if ((id != 0 && b->id == id) || strEqual(b->phone, query)) {
            if (!first) outChar(',');
            outBooking(b);
            first = 0;
        }
    }
    out("]}");
    return finish();
}

/* admin report: per show tickets, occupancy and collection */
EXPORT("api_report") int api_report(void) {
    int totalTickets = 0, totalCollection = 0, active = 0;
    ioLength = 0;
    out("{\"shows\":[");
    for (int s = 0; s < NUM_SHOWS; s++) {
        int tickets = 0, amount = 0;
        for (int i = 0; i < store.bookingCount; i++) {
            struct Booking *b = &store.bookings[i];
            if (b->active && b->showIndex == s) { tickets += b->count; amount += b->total; }
        }
        if (s) outChar(',');
        out("{"); outKey("sold"); outInt(tickets); outChar(',');
        outKey("available"); outInt(ROWS * COLS - tickets); outChar(',');
        outKey("occupancyX10"); outInt(tickets * 1000 / (ROWS * COLS)); outChar(',');
        outKey("collection"); outInt(amount); outChar('}');
        totalTickets += tickets;
        totalCollection += amount;
    }
    for (int i = 0; i < store.bookingCount; i++) if (store.bookings[i].active) active++;
    out("],"); outKey("tickets"); outInt(totalTickets); outChar(',');
    outKey("occupancyX10"); outInt(totalTickets * 1000 / (NUM_SHOWS * ROWS * COLS)); outChar(',');
    outKey("collection"); outInt(totalCollection); outChar(',');
    outKey("activeBookings"); outInt(active); outChar('}');
    return finish();
}

#else
/* =====================================================================
 *   TERMINAL PROGRAM (menu driven)  -  gcc cinemax.c -o cinemax
 * ===================================================================== */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

void saveData(void) {
    FILE *fp = fopen(DATA_FILE, "wb");
    if (fp == NULL) { printf("  Warning: could not save data.\n"); return; }
    fwrite(&store, sizeof(struct Store), 1, fp);
    fclose(fp);
}

void loadData(void) {
    FILE *fp = fopen(DATA_FILE, "rb");
    resetAll();                                      /* start empty */
    if (fp != NULL) {
        if (fread(&store, sizeof(struct Store), 1, fp) != 1 || !storeIsValid()) {
            printf("  Saved data was unreadable. Starting fresh.\n");
            store.bookingCount = 0;
            store.nextId = 1001;
        }
        fclose(fp);
    }
    rebuildSeats();
    if (store.bookingCount > 0) printf("  Loaded %d saved booking(s).\n", store.bookingCount);
}

void readLine(const char *prompt, char *buf, int size) {
    printf("%s", prompt);
    if (fgets(buf, size, stdin) == NULL) { printf("\nInput ended. Exiting.\n"); exit(0); }
    buf[strcspn(buf, "\r\n")] = '\0';
}

int readInt(const char *prompt) {
    char buf[50], *end;
    while (1) {
        readLine(prompt, buf, sizeof buf);
        long v = strtol(buf, &end, 10);
        if (end != buf && *end == '\0') return (int)v;
        printf("  Please enter a valid number.\n");
    }
}

void line(void) { printf("  ------------------------------------------------------------\n"); }

void listShows(void) {
    printf("\n  No.  Movie            Language   Time       Seats left\n");
    line();
    for (int i = 0; i < NUM_SHOWS; i++)
        printf("  %-4d %-16s %-10s %-10s %d/%d\n", i + 1, shows[i].movie,
               shows[i].language, shows[i].time, availableSeats(i), ROWS * COLS);
}

void showSeatLayout(int s) {
    printf("\n  %s (%s) - %s\n\n", shows[s].movie, shows[s].language, shows[s].time);
    printf("              [========== SCREEN ==========]\n\n       ");
    for (int c = 0; c < COLS; c++) { printf("%3d", c + 1); if (c == 4) printf(" "); }
    printf("\n");
    for (int r = 0; r < ROWS; r++) {
        printf("   %c   ", 'A' + r);
        for (int c = 0; c < COLS; c++) { printf("  %c", shows[s].seats[r][c]); if (c == 4) printf(" "); }
        printf("    %-8s Rs.%d\n", seatClass(r), seatPrice(r));
    }
    printf("\n   O = Available   X = Booked\n");
}

void printTicket(struct Booking *b) {
    struct Show *sh = &shows[b->showIndex];
    printf("\n  ==================== CINEMAX E-TICKET ====================\n");
    printf("   Booking ID : BK%d\n", b->id);
    printf("   Name       : %s\n", b->name);
    printf("   Phone      : %s\n", b->phone);
    printf("   Movie      : %s (%s)  %s\n", sh->movie, sh->language, sh->time);
    printf("   Seats      : ");
    for (int k = 0; k < b->count; k++)
        printf("%c%d%s", 'A' + b->row[k], b->col[k] + 1, k < b->count - 1 ? ", " : "\n");
    printf("   ----------------------------------------------------------\n");
    printf("   Base Price                               Rs. %9.2f\n", b->subtotal / 100.0);
    printf("   GST (18%%)                                Rs. %9.2f\n", b->gst / 100.0);
    printf("   TOTAL PAID                               Rs. %9.2f\n", b->total / 100.0);
    if (!b->active) {
        printf("   Cancellation Charge (10%%)                Rs. %9.2f\n", b->cancelCharge / 100.0);
        printf("   Refund                                   Rs. %9.2f\n", b->refund / 100.0);
    }
    printf("   Status     : %s\n", b->active ? "CONFIRMED" : "CANCELLED");
    printf("  ==========================================================\n");
}

int chooseShow(void) {
    listShows();
    int choice = readInt("\n  Select show number (0 to go back): ");
    if (choice < 1 || choice > NUM_SHOWS) {
        if (choice != 0) printf("  Invalid show number.\n");
        return -1;
    }
    return choice - 1;
}

void menuBook(void) {
    char seats[200], name[64], phone[32], when[32], error[120];
    int s = chooseShow();
    if (s < 0) return;
    if (availableSeats(s) == 0) { printf("  Sorry, this show is HOUSEFULL!\n"); return; }
    showSeatLayout(s);

    int rows[MAX_SEATS_PER_BOOKING], cols[MAX_SEATS_PER_BOOKING], sub, gst, total;
    while (1) {
        readLine("\n  Enter seats (e.g. D5, D6, G4): ", seats, sizeof seats);
        int count = validateSeatList(s, seats, rows, cols, error);
        if (count > 0) {
            calculateBill(rows, count, &sub, &gst, &total);
            printf("  %d seat(s): Base Rs.%.2f + GST Rs.%.2f = Rs.%.2f\n",
                   count, sub / 100.0, gst / 100.0, total / 100.0);
            break;
        }
        printf("  %s\n", error);
    }
    do { readLine("  Your name: ", name, sizeof name); }
    while (!validName(name) && printf("  Customer name cannot be empty.\n"));
    do { readLine("  Phone (10 digits): ", phone, sizeof phone); }
    while (!validPhone(phone) && printf("  Phone number must be strictly 10 numeric digits.\n"));

    char confirm[10];
    readLine("  Confirm booking? (y/n): ", confirm, sizeof confirm);
    if (confirm[0] != 'y' && confirm[0] != 'Y') { printf("  Booking not made.\n"); return; }

    time_t now = time(NULL);
    strftime(when, sizeof when, "%d/%m/%Y, %I:%M %p", localtime(&now));
    struct Booking *b = bookTickets(s, seats, name, phone, when, error);
    if (b == NULL_PTR) { printf("  %s\n", error); return; }
    saveData();
    printf("\n  Booking BK%d confirmed! Enjoy the movie.", b->id);
    printTicket(b);
}

void menuCancel(void) {
    char text[40], error[120], confirm[10];
    readLine("\n  Enter Booking ID to cancel (e.g. BK1001): ", text, sizeof text);
    struct Booking *b = findBooking(parseBookingId(text));
    if (b == NULL_PTR)  { printf("  Booking ID not found.\n"); return; }
    if (!b->active)     { printf("  Booking BK%d has already been cancelled.\n", b->id); return; }
    printTicket(b);
    printf("  Cancellation charge (10%%): Rs.%.2f   Refund: Rs.%.2f\n",
           b->total * CANCEL_PERCENT / 100 / 100.0, (b->total - b->total * CANCEL_PERCENT / 100) / 100.0);
    readLine("  Confirm cancellation? (y/n): ", confirm, sizeof confirm);
    if (confirm[0] != 'y' && confirm[0] != 'Y') { printf("  Cancellation aborted.\n"); return; }
    if (cancelBooking(b->id, error)) {
        saveData();
        printf("  Booking BK%d cancelled. Seats released. Refund: Rs.%.2f\n", b->id, b->refund / 100.0);
    }
}

void menuFind(void) {
    char query[40];
    readLine("\n  Enter Booking ID or 10-digit phone number: ", query, sizeof query);
    int id = parseBookingId(query), found = 0;
    for (int i = store.bookingCount - 1; i >= 0; i--) {
        struct Booking *b = &store.bookings[i];
        if ((id != 0 && b->id == id) || strEqual(b->phone, query)) { printTicket(b); found++; }
    }
    if (!found) printf("  No bookings found for \"%s\".\n", query);
}

void menuReport(void) {
    int totalTickets = 0, totalAmount = 0;
    printf("\n  ===================== ADMIN SALES REPORT =====================\n");
    printf("  %-14s %-9s %5s %9s %10s %12s\n", "Movie", "Time", "Sold", "Available", "Occupancy", "Collection");
    line();
    for (int s = 0; s < NUM_SHOWS; s++) {
        int tickets = 0, amount = 0;
        for (int i = 0; i < store.bookingCount; i++) {
            struct Booking *b = &store.bookings[i];
            if (b->active && b->showIndex == s) { tickets += b->count; amount += b->total; }
        }
        printf("  %-14s %-9s %5d %9d %9.1f%% %12.2f\n", shows[s].movie, shows[s].time,
               tickets, ROWS * COLS - tickets, 100.0 * tickets / (ROWS * COLS), amount / 100.0);
        totalTickets += tickets;
        totalAmount += amount;
    }
    line();
    printf("  Total tickets: %d   Occupancy: %.1f%%   Collection: Rs.%.2f\n", totalTickets,
           100.0 * totalTickets / (NUM_SHOWS * ROWS * COLS), totalAmount / 100.0);
}

int main(void) {
    printf("\n  ************************************************\n");
    printf("  *   CINEMAX - MOVIE TICKET BOOKING SYSTEM      *\n");
    printf("  ************************************************\n");
    loadData();

    while (1) {
        printf("\n  ================= MAIN MENU =================\n");
        printf("   1. Show movies and timings\n");
        printf("   2. View seat layout\n");
        printf("   3. Book tickets\n");
        printf("   4. Find ticket (Booking ID or phone)\n");
        printf("   5. Cancel booking\n");
        printf("   6. Admin report\n");
        printf("   7. Reset all bookings\n");
        printf("   8. Exit\n");
        int choice = readInt("  Enter your choice: ");

        switch (choice) {
        case 1: listShows(); break;
        case 2: { int s = chooseShow(); if (s >= 0) showSeatLayout(s); break; }
        case 3: menuBook(); break;
        case 4: menuFind(); break;
        case 5: menuCancel(); break;
        case 6: menuReport(); break;
        case 7: {
            char confirm[10];
            readLine("  Clear ALL bookings? (y/n): ", confirm, sizeof confirm);
            if (confirm[0] == 'y' || confirm[0] == 'Y') { resetAll(); saveData(); printf("  All bookings cleared.\n"); }
            break;
        }
        case 8:
            saveData();
            printf("\n  Thank you for using CINEMAX. Enjoy your movie!\n");
            return 0;
        default:
            printf("  Invalid choice. Enter 1 to 8.\n");
        }
    }
}
#endif

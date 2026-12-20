// ===============================================================
//   MOVIE TICKET BOOKING SYSTEM (CINEMAX)  -  C Programming CBP
//   C. Pavan Sri Vaibhav (26071F0006)
//   Topics used: structures, 2D arrays, strings, functions,
//                pointers, switch-case, loops, file handling
// ===============================================================
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define ROWS 8
#define COLS 10
#define NUM_SHOWS 6
#define MAX_BOOKINGS 200
#define MAX_SEATS_PER_BOOKING 10
#define DATA_FILE "bookings.dat"
#define GST_RATE 0.18

// ---------------- Structures ----------------
struct Show {
    char movie[40];
    char language[15];
    char time[12];
    char seats[ROWS][COLS];      // 'O' = available, 'X' = booked
};

struct Booking {
    int id;
    char name[40];
    char phone[15];
    int showIndex;
    int count;
    int row[MAX_SEATS_PER_BOOKING];
    int col[MAX_SEATS_PER_BOOKING];
    float subtotal;
    float gst;
    float total;
    int active;                  // 1 = booked, 0 = cancelled
};

// ---------------- Global data ----------------
struct Show shows[NUM_SHOWS] = {
    {"Kalki 2898 AD", "Telugu",  "02:30 PM", {{0}}},
    {"Kalki 2898 AD", "Telugu",  "07:00 PM", {{0}}},
    {"Stree 2",       "Hindi",   "03:15 PM", {{0}}},
    {"Stree 2",       "Hindi",   "08:15 PM", {{0}}},
    {"Interstellar",  "English", "04:00 PM", {{0}}},
    {"Interstellar",  "English", "09:30 PM", {{0}}}
};

struct Booking bookings[MAX_BOOKINGS];
int bookingCount = 0;
int nextId = 1001;

// ---------------- Input helpers ----------------
// Reads a full line safely. Exits cleanly if input ends.
void readLine(const char *prompt, char *buf, int size) {
    printf("%s", prompt);
    if (fgets(buf, size, stdin) == NULL) {
        printf("\nInput ended. Exiting.\n");
        exit(0);
    }
    buf[strcspn(buf, "\r\n")] = '\0';
}

int readInt(const char *prompt) {
    char buf[50];
    char *end;
    while (1) {
        readLine(prompt, buf, sizeof buf);
        long v = strtol(buf, &end, 10);
        if (end != buf && *end == '\0')
            return (int)v;
        printf("  Please enter a valid number.\n");
    }
}

// ---------------- Pricing ----------------
const char *seatClass(int row) {
    if (row < 3) return "Silver";
    if (row < 6) return "Gold";
    return "Platinum";
}

float seatPrice(int row) {
    if (row < 3) return 150.0f;      // rows A-C
    if (row < 6) return 200.0f;      // rows D-F
    return 300.0f;                   // rows G-H
}

// ---------------- File handling ----------------
void saveData(void) {
    FILE *fp = fopen(DATA_FILE, "wb");
    if (fp == NULL) {
        printf("  Warning: could not save data.\n");
        return;
    }
    fwrite(&bookingCount, sizeof(int), 1, fp);
    fwrite(&nextId, sizeof(int), 1, fp);
    fwrite(bookings, sizeof(struct Booking), bookingCount, fp);
    fclose(fp);
}

void loadData(void) {
    // Start with all seats available
    for (int s = 0; s < NUM_SHOWS; s++)
        for (int r = 0; r < ROWS; r++)
            for (int c = 0; c < COLS; c++)
                shows[s].seats[r][c] = 'O';

    FILE *fp = fopen(DATA_FILE, "rb");
    if (fp == NULL)
        return;                      // first run, no saved data yet

    if (fread(&bookingCount, sizeof(int), 1, fp) != 1 ||
        fread(&nextId, sizeof(int), 1, fp) != 1 ||
        bookingCount < 0 || bookingCount > MAX_BOOKINGS ||
        fread(bookings, sizeof(struct Booking), bookingCount, fp) != (size_t)bookingCount) {
        printf("  Saved data was unreadable. Starting fresh.\n");
        bookingCount = 0;
        nextId = 1001;
        fclose(fp);
        return;
    }
    fclose(fp);

    // Mark seats of active bookings as booked
    for (int i = 0; i < bookingCount; i++) {
        struct Booking *b = &bookings[i];
        if (!b->active) continue;
        for (int k = 0; k < b->count; k++)
            shows[b->showIndex].seats[b->row[k]][b->col[k]] = 'X';
    }
    printf("  Loaded %d saved booking(s).\n", bookingCount);
}

// ---------------- Display functions ----------------
void line(void) {
    printf("------------------------------------------------------------\n");
}

int availableSeats(int s) {
    int count = 0;
    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS; c++)
            if (shows[s].seats[r][c] == 'O') count++;
    return count;
}

void listShows(void) {
    printf("\n  No.  Movie              Language   Time        Seats left\n");
    line();
    for (int i = 0; i < NUM_SHOWS; i++)
        printf("  %-4d %-18s %-10s %-11s %d/%d\n", i + 1, shows[i].movie,
               shows[i].language, shows[i].time, availableSeats(i), ROWS * COLS);
}

void showSeatLayout(int s) {
    printf("\n  %s (%s) - %s\n\n", shows[s].movie, shows[s].language, shows[s].time);
    printf("              [========== SCREEN ==========]\n\n");
    printf("       ");
    for (int c = 0; c < COLS; c++) {
        printf("%3d", c + 1);
        if (c == 4) printf(" ");                   // aisle in the middle
    }
    printf("\n");
    for (int r = 0; r < ROWS; r++) {
        printf("   %c   ", 'A' + r);
        for (int c = 0; c < COLS; c++) {
            printf("  %c", shows[s].seats[r][c]);
            if (c == 4) printf(" ");               // aisle in the middle
        }
        printf("    %-8s Rs.%.0f\n", seatClass(r), seatPrice(r));
    }
    printf("\n   O = Available   X = Booked\n");
}

void printTicket(struct Booking *b) {
    struct Show *sh = &shows[b->showIndex];
    printf("\n  ==================== MOVIE TICKET ====================\n");
    printf("   Booking ID : %d\n", b->id);
    printf("   Name       : %s\n", b->name);
    printf("   Phone      : %s\n", b->phone);
    printf("   Movie      : %s (%s)\n", sh->movie, sh->language);
    printf("   Show Time  : %s\n", sh->time);
    printf("   Seats      : ");
    for (int k = 0; k < b->count; k++)
        printf("%c%d%s", 'A' + b->row[k], b->col[k] + 1, k < b->count - 1 ? ", " : "\n");
    printf("   ----------------------------------------------------\n");
    for (int k = 0; k < b->count; k++)
        printf("   %c%-3d %-9s                      Rs. %8.2f\n", 'A' + b->row[k],
               b->col[k] + 1, seatClass(b->row[k]), seatPrice(b->row[k]));
    printf("   ----------------------------------------------------\n");
    printf("   Subtotal                              Rs. %8.2f\n", b->subtotal);
    printf("   GST (18%%)                             Rs. %8.2f\n", b->gst);
    printf("   TOTAL                                 Rs. %8.2f\n", b->total);
    printf("   Status     : %s\n", b->active ? "CONFIRMED" : "CANCELLED");
    printf("  ======================================================\n");
}

// ---------------- Helper: choose a show ----------------
int chooseShow(void) {
    listShows();
    int choice = readInt("\n  Select show number (0 to go back): ");
    if (choice == 0) return -1;
    if (choice < 1 || choice > NUM_SHOWS) {
        printf("  Invalid show number.\n");
        return -1;
    }
    return choice - 1;
}

// Converts text like "D5" into row/col. Returns 1 if valid.
int parseSeat(const char *text, int *row, int *col) {
    if (strlen(text) < 2) return 0;
    char letter = toupper((unsigned char)text[0]);
    int number = atoi(text + 1);
    for (int i = 1; text[i]; i++)
        if (!isdigit((unsigned char)text[i])) return 0;
    if (letter < 'A' || letter >= 'A' + ROWS) return 0;
    if (number < 1 || number > COLS) return 0;
    *row = letter - 'A';
    *col = number - 1;
    return 1;
}

int validPhone(const char *p) {
    if (strlen(p) != 10) return 0;
    for (int i = 0; p[i]; i++)
        if (!isdigit((unsigned char)p[i])) return 0;
    return 1;
}

// ---------------- Main features ----------------
void bookTickets(void) {
    if (bookingCount >= MAX_BOOKINGS) {
        printf("  Booking limit reached.\n");
        return;
    }
    int s = chooseShow();
    if (s < 0) return;

    int freeSeats = availableSeats(s);
    if (freeSeats == 0) {
        printf("  Sorry, this show is HOUSEFULL!\n");
        return;
    }
    showSeatLayout(s);

    int n = readInt("\n  How many tickets? ");
    if (n < 1 || n > MAX_SEATS_PER_BOOKING) {
        printf("  You can book 1 to %d tickets at a time.\n", MAX_SEATS_PER_BOOKING);
        return;
    }
    if (n > freeSeats) {
        printf("  Only %d seat(s) are available.\n", freeSeats);
        return;
    }

    struct Booking b;
    memset(&b, 0, sizeof b);
    b.showIndex = s;

    for (int k = 0; k < n; k++) {
        char text[20];
        int r, c, ok = 0;
        while (!ok) {
            printf("  Seat %d of %d (e.g. D5): ", k + 1, n);
            readLine("", text, sizeof text);
            if (!parseSeat(text, &r, &c)) {
                printf("    Invalid seat. Use row A-%c and number 1-%d.\n", 'A' + ROWS - 1, COLS);
                continue;
            }
            if (shows[s].seats[r][c] == 'X') {
                printf("    Seat %c%d is already booked. Choose another.\n", 'A' + r, c + 1);
                continue;
            }
            int duplicate = 0;
            for (int j = 0; j < k; j++)
                if (b.row[j] == r && b.col[j] == c) duplicate = 1;
            if (duplicate) {
                printf("    You already selected this seat.\n");
                continue;
            }
            ok = 1;
        }
        b.row[k] = r;
        b.col[k] = c;
        b.subtotal += seatPrice(r);
    }
    b.count = n;

    do {
        readLine("  Your name: ", b.name, sizeof b.name);
    } while (strlen(b.name) == 0 && printf("    Name cannot be empty.\n"));

    do {
        readLine("  Phone (10 digits): ", b.phone, sizeof b.phone);
    } while (!validPhone(b.phone) && printf("    Enter a valid 10-digit number.\n"));

    b.gst = b.subtotal * GST_RATE;
    b.total = b.subtotal + b.gst;

    printf("\n  Amount to pay: Rs. %.2f (incl. GST)\n", b.total);
    char confirm[10];
    readLine("  Confirm booking? (y/n): ", confirm, sizeof confirm);
    if (tolower((unsigned char)confirm[0]) != 'y') {
        printf("  Booking cancelled. No seats were reserved.\n");
        return;
    }

    b.id = nextId++;
    b.active = 1;
    for (int k = 0; k < n; k++)
        shows[s].seats[b.row[k]][b.col[k]] = 'X';
    bookings[bookingCount++] = b;
    saveData();

    printf("\n  Booking successful!");
    printTicket(&bookings[bookingCount - 1]);
}

struct Booking *findBooking(int id) {
    for (int i = 0; i < bookingCount; i++)
        if (bookings[i].id == id)
            return &bookings[i];
    return NULL;
}

void cancelBooking(void) {
    int id = readInt("\n  Enter Booking ID to cancel: ");
    struct Booking *b = findBooking(id);
    if (b == NULL) {
        printf("  No booking found with ID %d.\n", id);
        return;
    }
    if (!b->active) {
        printf("  Booking %d is already cancelled.\n", id);
        return;
    }
    printTicket(b);
    char confirm[10];
    readLine("  Cancel this booking? (y/n): ", confirm, sizeof confirm);
    if (tolower((unsigned char)confirm[0]) != 'y') {
        printf("  Cancellation aborted.\n");
        return;
    }
    for (int k = 0; k < b->count; k++)
        shows[b->showIndex].seats[b->row[k]][b->col[k]] = 'O';
    b->active = 0;
    saveData();

    float refund = b->total * 0.90f;   // 10% cancellation charge
    printf("\n  Booking %d cancelled. Seats released.\n", id);
    printf("  Refund amount (after 10%% charge): Rs. %.2f\n", refund);
}

void viewTicket(void) {
    int id = readInt("\n  Enter Booking ID: ");
    struct Booking *b = findBooking(id);
    if (b == NULL)
        printf("  No booking found with ID %d.\n", id);
    else
        printTicket(b);
}

void searchByPhone(void) {
    char phone[15];
    readLine("\n  Enter phone number: ", phone, sizeof phone);
    int found = 0;
    for (int i = 0; i < bookingCount; i++) {
        if (strcmp(bookings[i].phone, phone) == 0) {
            struct Booking *b = &bookings[i];
            printf("  ID %d | %-15s | %-13s %s | %d seat(s) | Rs. %.2f | %s\n",
                   b->id, b->name, shows[b->showIndex].movie, shows[b->showIndex].time,
                   b->count, b->total, b->active ? "CONFIRMED" : "CANCELLED");
            found++;
        }
    }
    if (!found) printf("  No bookings found for %s.\n", phone);
}

void adminReport(void) {
    float grandTotal = 0;
    int grandTickets = 0;
    printf("\n  ===================== COLLECTION REPORT =====================\n");
    printf("  %-14s %-9s %8s %10s %13s\n", "Movie", "Time", "Tickets", "Occupancy", "Collection");
    line();
    for (int s = 0; s < NUM_SHOWS; s++) {
        int tickets = 0;
        float amount = 0;
        for (int i = 0; i < bookingCount; i++) {
            if (bookings[i].active && bookings[i].showIndex == s) {
                tickets += bookings[i].count;
                amount += bookings[i].total;
            }
        }
        float occupancy = 100.0f * tickets / (ROWS * COLS);
        printf("  %-14s %-9s %8d %9.1f%% %13.2f\n", shows[s].movie, shows[s].time,
               tickets, occupancy, amount);
        grandTotal += amount;
        grandTickets += tickets;
    }
    line();
    printf("  %-24s %8d %24.2f\n", "TOTAL", grandTickets, grandTotal);

    int cancelled = 0;
    for (int i = 0; i < bookingCount; i++)
        if (!bookings[i].active) cancelled++;
    printf("\n  Total bookings: %d   Active: %d   Cancelled: %d\n",
           bookingCount, bookingCount - cancelled, cancelled);
}

// ---------------- Main ----------------
int main(void) {
    printf("\n  ************************************************\n");
    printf("  *     WELCOME TO CINEMAX MOVIE TICKET BOOKING  *\n");
    printf("  ************************************************\n");
    loadData();

    while (1) {
        printf("\n  ================ MAIN MENU ================\n");
        printf("   1. Show movies and timings\n");
        printf("   2. View seat layout\n");
        printf("   3. Book tickets\n");
        printf("   4. Cancel booking\n");
        printf("   5. View ticket (by Booking ID)\n");
        printf("   6. Find my bookings (by phone)\n");
        printf("   7. Collection report (Admin)\n");
        printf("   8. Exit\n");
        int choice = readInt("  Enter your choice: ");

        switch (choice) {
        case 1: listShows(); break;
        case 2: {
            int s = chooseShow();
            if (s >= 0) showSeatLayout(s);
            break;
        }
        case 3: bookTickets(); break;
        case 4: cancelBooking(); break;
        case 5: viewTicket(); break;
        case 6: searchByPhone(); break;
        case 7: adminReport(); break;
        case 8:
            saveData();
            printf("\n  Thank you for using CINEMAX. Enjoy your movie!\n");
            return 0;
        default:
            printf("  Invalid choice. Enter 1 to 8.\n");
        }
    }
}

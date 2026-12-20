# CINEMAX – Movie Ticket Booking System (C Programming CBP)

**C. Pavan Sri Vaibhav (26071F0006)** · MCA, Department of IT, VNRVJIET · Course: C Programming Laboratory (25PC1CA02) · Guide: Dr. B. V. Seshukumari

All of the booking logic is written in **C** in one file, `cinemax.c`. The same file runs two ways:

| How | What runs | Command |
|---|---|---|
| Terminal program | `cinemax.c` compiled with gcc, menu-driven | `gcc cinemax.c -o cinemax` then `./cinemax` |
| Website | `cinemax.c` compiled to **WebAssembly**, embedded in `index.html` | open the GitHub Pages link |

On the website, HTML/CSS/JavaScript only draw the screen and pass clicks to the C functions (`bookTickets()`, `cancelBooking()`, `calculateBill()`, `validateSeatList()`, `api_report()` …). Prices, GST, validation, seat maps and the report are all computed in C.

## Features
- 6 shows (3 movies × 2 timings), each with an 8 × 10 seat grid (`char seats[ROWS][COLS]`)
- Silver (A–C) ₹150 · Gold (D–F) ₹200 · Platinum (G–H) ₹300, plus 18% GST
- Book up to 10 seats; rejects invalid seat codes, duplicates, booked seats, empty names and phone numbers that are not 10 digits
- Find a ticket by booking ID or phone number
- Cancel with a 10% charge; seats are freed at once
- Admin report: tickets sold, occupancy and collection per show
- Bookings saved in `bookings.dat` (a binary file in the terminal version; the same bytes in browser storage on the website)

## C concepts used
`#define` constants · `struct Show`, `struct Booking`, `struct Store` · 2D array · arrays of structures · pointers (`struct Booking *`, `int *row`) · strings · functions · loops · `switch-case` menu · file handling (`fopen`, `fwrite`, `fread`, `fclose`)

## Files
- `cinemax.c` – the complete program (core logic + terminal menu + WebAssembly interface)
- `index.html` – the website: the compiled C (WebAssembly) and the page layout
- `build.sh` – rebuilds the terminal program and the WebAssembly module (`gcc` and `clang`)

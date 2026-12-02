# Vehicle Rental System

**Team:** Code Titans
**Language:** C (console application, CSV file storage)

A menu-driven vehicle rental management system written in C. Vehicles, bookings and bills are
stored as plain CSV files, so the data survives between runs and can be inspected in any editor.

---

## Team Members

| Name   | Student ID   |
| ------ | ------------ |
| Mugdho | 253-35-090   |
| Shuchi | 253-35-159   |
| Masum  | 253-35-639   |
| Saif   | 253-35-277   |

---

## About the Project

The system has two sides:

- **Customer** — browse the available vehicles, get a cost estimate, make a booking,
  look up their own bookings with a phone number, and cancel a booking.
- **Admin** — log in, then manage vehicles, handle rentals and vehicle returns, and work
  with billing.

Data is never held only in memory: every change is written straight back to the CSV files.
A vehicle is marked **Rented** the moment it is booked, so the same vehicle cannot be
double-booked.

---

## Features

### Customer menu

| Option | What it does |
| ------ | ------------ |
| Browse available vehicles | Lists only vehicles whose status is `Available` (ID, registration number, model, type) |
| Cost estimate and booking | Picks an available vehicle, asks rental days (1–90), driver and insurance options, shows the estimate, then confirms and saves the booking |
| My bookings | Asks for the customer's 11-digit phone number and lists every booking made with it |
| Cancel booking | Booking ID + phone number must match an **Active** booking; cancelling sets it to `Cancelled` and returns the vehicle to `Available` |

### Admin panel

Login: **username `admin`**, **password `1234`** — three attempts, then it returns to the main menu.

| Option | What it does |
| ------ | ------------ |
| Vehicle management | Add, update, remove and list vehicles. Registration numbers are checked for duplicates, and a vehicle status is one of `Available`, `Rented`, `Maintenance` |
| Rentals and returns | Shows all rentals currently out and processes a return, which closes the booking and frees the vehicle |
| Billing | Cost calculation and bill generation (see *Module status*) |

### Validation built into the program

- Phone numbers must be exactly 11 digits
- Rental length is limited to 1–90 days
- Dates must be real dates in `YYYY-MM-DD` format
- Text fields cannot be empty and cannot contain a comma (so the CSV stays valid)
- Yes/no answers are normalised, and case is ignored when comparing vehicle type names

---

## Module Status

| Module | File | Status |
| ------ | ---- | ------ |
| Shared structures, constants | `src/common.h` | Complete |
| Utilities (input, dates, CSV, memory) | `src/utils.c`, `src/utils.h` | Complete |
| Main menu and admin login | `src/main.c` | Complete |
| Module 1 — Vehicle management | `src/vehicle.c`, `src/vehicle.h` | Complete |
| Module 2 — Customer booking | `src/booking.c`, `src/booking.h` | Complete |
| Module 3 — Rentals and returns | `src/rental.c`, `src/rental.h` | Complete |
| Module 4 — Billing and cost calculation | `src/billing.c`, `src/billing.h` | Interface complete; `billing.c` is still the stub, so billing functions print `"Billing module is not added yet."` |

`src/billing.h` already defines the `Bill` structure (`baseCost`, `driverFee`, `insuranceFee`,
`discount`, `lateFee`, `damageFee`, `vat`, `total`) and the `getDailyRate`, `calculateBill`,
`generateBill` and `showEstimate` functions, so the module can be filled in without touching
the other files.

---

## Project Structure

```
vehicle-rental-system/
└── team-starter/
    ├── .vscode/
    │   └── tasks.json          # Build / Build and Run tasks
    ├── data/
    │   ├── vehicles.csv        # vehicle records
    │   ├── bookings.csv        # customer bookings
    │   └── bills.csv           # generated bills
    ├── src/
    │   ├── main.c              # entry point, main menu, admin login
    │   ├── common.h            # Vehicle / Booking structures, constants
    │   ├── utils.c / utils.h   # input, validation, dates, CSV, memory helpers
    │   ├── vehicle.c / .h      # Module 1 - vehicle management
    │   ├── booking.c / .h      # Module 2 - customer booking
    │   ├── rental.c / .h       # Module 3 - rentals and returns
    │   └── billing.c / .h      # Module 4 - billing
    ├── .gitignore
    └── run.bat                 # one-click build and run on Windows
```

---

## Data Files

**`data/vehicles.csv`**

```
id,regNo,model,type,status
1,DHK-GA-1101,Toyota Axio,Car,Available
```

**`data/bookings.csv`**

```
id,vehicleId,customer,phone,startDate,days,withDriver,withInsurance,status
```

`status` is one of `Active`, `Returned`, `Cancelled`.

**`data/bills.csv`**

```
billId,bookingId,customer,regNo,type,returnDate,days,lateDays,baseCost,driverFee,
insuranceFee,discount,lateFee,damageFee,vat,total
```

Files are written through a temporary file that then replaces the original, so a crash
during a save cannot leave a half-written CSV behind.

---

## Requirements

- A C compiler with C99 support — **GCC** (MinGW-w64 on Windows, or any GCC/Clang on Linux/macOS)
- Optional: **Visual Studio Code** with the C/C++ extension for editing and debugging

The program uses only the C standard library (`stdio.h`, `stdlib.h`, `string.h`, `ctype.h`) —
no external dependencies.

---

## Build and Run

### Windows, one click

Double-click **`run.bat`**, or from a terminal inside `team-starter/`:

```bat
run.bat
```

### Manual build

From inside `team-starter/`:

```bat
gcc -Wall -Wextra src/main.c src/utils.c src/vehicle.c src/booking.c src/rental.c src/billing.c -o vrs.exe
vrs.exe
```

On Linux/macOS the same command produces `vrs` instead of `vrs.exe`.

### Visual Studio Code

Open the **`team-starter`** folder (not the repository root, so `.vscode/tasks.json` is picked up),
then press:

- `Ctrl+Shift+B` → **Build and Run** (builds `vrs.exe` and launches it in the integrated terminal)
- `Ctrl+Shift+B`, then choose **Build** → compile only

The tasks use `gcc` from `PATH`; if the compiler is somewhere else, point the task's
`command` at it or add the compiler's `bin` folder to `PATH`.

---

## How to Use It

1. Start the program — the main menu appears.
2. **Customer flow:** choose `2`, browse the vehicles, run a cost estimate, confirm a booking,
   then note the booking ID it prints.
3. **Admin flow:** choose `1`, log in with `admin` / `1234`, then manage vehicles, view
   rentals that are out, and process a return when the vehicle comes back.
4. All changes are saved to `data/*.csv` immediately.

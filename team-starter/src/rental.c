/* rental.c - Module 3: Rental Monitoring and Return Processing */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "rental.h"
#include "booking.h"
#include "vehicle.h"
#include "billing.h"
#include "utils.h"

void showOngoingRentals(void)
{
    Booking *list;
    int count = loadBookings(&list);
    int i, shown = 0;

    printf("\n%-5s %-8s %-20s %-13s %-12s %s\n",
           "BkID", "Vehicle", "Customer", "Phone", "Start", "Days");
    printf("------------------------------------------------------------------\n");
    for (i = 0; i < count; i++) {
        if (strcmp(list[i].status, B_ACTIVE) != 0)
            continue;
        printf("%-5d %-8d %-20s %-13s %-12s %d\n", list[i].id, list[i].vehicleId,
               list[i].customer, list[i].phone, list[i].startDate, list[i].days);
        shown++;
    }
    if (shown == 0)
        printf("No ongoing rental.\n");
    free(list);
}

void processReturn(void)
{
    Booking *bookings;
    Vehicle *vehicles;
    char returnDate[DATE_LEN];
    int bookingCount, vehicleCount, b, v, lateDays, needsRepair;
    long usedDays;
    double damageFee;

    showOngoingRentals();
    bookingCount = loadBookings(&bookings);
    vehicleCount = loadVehicles(&vehicles);

    b = findBooking(bookings, bookingCount,
                    readInt("\nBooking ID to return (0 = back): ", 0, 100000));
    if (b < 0 || strcmp(bookings[b].status, B_ACTIVE) != 0) {
        printf("No return processed.\n");
        free(bookings);
        free(vehicles);
        return;
    }
    v = findVehicle(vehicles, vehicleCount, bookings[b].vehicleId);
    if (v < 0) {
        printf("Error: vehicle record not found.\n");
        free(bookings);
        free(vehicles);
        return;
    }

    while (1) {
        readDate("Return date (YYYY-MM-DD): ", returnDate);
        if (dateToDays(returnDate) >= dateToDays(bookings[b].startDate))
            break;
        printf("  Return date cannot be before the start date (%s).\n", bookings[b].startDate);
    }

    /* Example: start 1 Dec, 3 days, due back 4 Dec. Return on 6 Dec = 2 late days. */
    usedDays = dateToDays(returnDate) - dateToDays(bookings[b].startDate);
    lateDays = (usedDays > bookings[b].days) ? (int)(usedDays - bookings[b].days) : 0;
    printf("Late days: %d\n", lateDays);

    damageFee = readMoney("Damage fee (0 if none): ");
    needsRepair = readYesNo("Send vehicle to maintenance? (y/n): ");

    /* Billing module creates and saves the bill first. */
    if (generateBill(&bookings[b], &vehicles[v], returnDate, lateDays, damageFee)) {
        copyText(bookings[b].status, B_RETURNED, STATUS_LEN);
        if (saveBookings(bookings, bookingCount)
            && setVehicleStatus(vehicles[v].id, needsRepair ? V_MAINTENANCE : V_AVAILABLE))
            printf("\nReturn completed successfully.\n");
    }
    free(bookings);
    free(vehicles);
}

void rentalAdminMenu(void)
{
    int choice;
    do {
        printf("\n--- Rentals and Returns ---\n");
        printf("1. View ongoing rentals\n2. Process a return\n0. Back\n");
        choice = readInt("Choice: ", 0, 2);
        switch (choice) {
            case 1: showOngoingRentals(); pauseScreen(); break;
            case 2: processReturn(); pauseScreen(); break;
            default: break;
        }
    } while (choice != 0);
}

/* booking.c - Module 2: Customer Booking (browse, estimate, book, cancel) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "booking.h"
#include "vehicle.h"
#include "billing.h"
#include "utils.h"

#define BOOKING_HEADER "id,vehicleId,customer,phone,startDate,days,withDriver,withInsurance,status"

int loadBookings(Booking **list)
{
    char path[200], line[LINE_LEN];
    char *f[9];
    int count = 0, capacity = 0;
    FILE *fp;

    *list = NULL;
    dataPath("bookings.csv", path, sizeof(path));
    fp = fopen(path, "r");
    if (fp == NULL)
        return 0;
    if (fgets(line, sizeof(line), fp) == NULL) {
        fclose(fp);
        return 0;
    }
    while (fgets(line, sizeof(line), fp) != NULL) {
        Booking *b;
        if (splitCSV(line, f, 9) != 9)
            continue;
        *list = growArray(*list, count, &capacity, sizeof(Booking));
        b = &(*list)[count++];
        b->id = atoi(f[0]);
        b->vehicleId = atoi(f[1]);
        copyText(b->customer, f[2], sizeof(b->customer));
        copyText(b->phone, f[3], sizeof(b->phone));
        copyText(b->startDate, f[4], sizeof(b->startDate));
        b->days = atoi(f[5]);
        b->withDriver = atoi(f[6]);
        b->withInsurance = atoi(f[7]);
        copyText(b->status, f[8], sizeof(b->status));
    }
    fclose(fp);
    return count;
}

int saveBookings(const Booking *list, int count)
{
    char path[200], temp[220];
    FILE *fp;
    int i;

    dataPath("bookings.csv", path, sizeof(path));
    snprintf(temp, sizeof(temp), "%s.tmp", path);
    fp = fopen(temp, "w");
    if (fp == NULL) {
        printf("Error: cannot write booking file.\n");
        return 0;
    }
    fprintf(fp, "%s\n", BOOKING_HEADER);
    for (i = 0; i < count; i++)
        fprintf(fp, "%d,%d,%s,%s,%s,%d,%d,%d,%s\n", list[i].id, list[i].vehicleId,
                list[i].customer, list[i].phone, list[i].startDate, list[i].days,
                list[i].withDriver, list[i].withInsurance, list[i].status);
    fclose(fp);
    return replaceFile(temp, path);
}

int findBooking(const Booking *list, int count, int id)
{
    int i;
    for (i = 0; i < count; i++)
        if (list[i].id == id)
            return i;
    return -1;
}

static void readPhone(char *phone)
{
    while (1) {
        readText("Phone (11 digits): ", phone, PHONE_LEN);
        if (strlen(phone) == 11 && strspn(phone, "0123456789") == 11)
            return;
        printf("  Phone number must be exactly 11 digits.\n");
    }
}

/* Asks for a vehicle that is Available. Returns 1 and fills *out, or 0. */
static int chooseAvailableVehicle(Vehicle *out)
{
    Vehicle *list;
    int count, index, found = 0;

    showVehicles(1);
    count = loadVehicles(&list);
    index = findVehicle(list, count, readInt("\nEnter vehicle ID (0 = back): ", 0, 100000));
    if (index >= 0 && strcmp(list[index].status, V_AVAILABLE) == 0) {
        *out = list[index];
        found = 1;
    } else {
        printf("This vehicle is not available.\n");
    }
    free(list);
    return found;
}

/* Shows the cost estimate and books the vehicle if the customer agrees. */
static void estimateAndBook(void)
{
    Vehicle v;
    Booking *list, b;
    int count, capacity, i, maxId = 0;

    if (!chooseAvailableVehicle(&v))
        return;

    memset(&b, 0, sizeof(b));
    b.vehicleId = v.id;
    b.days = readInt("Number of rental days (1-90): ", 1, 90);
    b.withDriver = 0;
    if (!equalsIgnoreCase(v.type, "Bike"))
        b.withDriver = readYesNo("Need a driver? (y/n): ");
    b.withInsurance = readYesNo("Add insurance? (y/n): ");

    showEstimate(v.type, b.days, b.withDriver, b.withInsurance);
    if (!readYesNo("\nConfirm booking? (y/n): "))
        return;

    readText("Customer name: ", b.customer, sizeof(b.customer));
    readPhone(b.phone);
    readDate("Start date (YYYY-MM-DD): ", b.startDate);
    copyText(b.status, B_ACTIVE, STATUS_LEN);

    count = loadBookings(&list);
    for (i = 0; i < count; i++)
        if (list[i].id > maxId)
            maxId = list[i].id;
    b.id = maxId + 1;
    capacity = count;
    list = growArray(list, count, &capacity, sizeof(Booking));
    list[count++] = b;

    /* The vehicle becomes Rented, so nobody else can book it (no double booking). */
    if (saveBookings(list, count) && setVehicleStatus(v.id, V_RENTED))
        printf("\nBooking successful! Your Booking ID is %d\n", b.id);
    free(list);
}

static void myBookings(void)
{
    char phone[PHONE_LEN];
    Booking *list;
    int count, i, shown = 0;

    readPhone(phone);
    count = loadBookings(&list);
    for (i = 0; i < count; i++) {
        if (strcmp(list[i].phone, phone) != 0)
            continue;
        printf("Booking %d | Vehicle %d | %s | Start %s | %d day(s) | %s\n",
               list[i].id, list[i].vehicleId, list[i].customer,
               list[i].startDate, list[i].days, list[i].status);
        shown++;
    }
    if (shown == 0)
        printf("No booking found.\n");
    free(list);
}

static void cancelBooking(void)
{
    Booking *list;
    char phone[PHONE_LEN];
    int count, index, id;

    id = readInt("Booking ID: ", 1, 100000);
    readPhone(phone);
    count = loadBookings(&list);
    index = findBooking(list, count, id);
    if (index < 0 || strcmp(list[index].phone, phone) != 0
        || strcmp(list[index].status, B_ACTIVE) != 0) {
        printf("No active booking matches this ID and phone.\n");
    } else {
        printf("Note: cancel only if you have NOT taken the vehicle.\n");
        if (readYesNo("Cancel this booking? (y/n): ")) {
            copyText(list[index].status, B_CANCELLED, STATUS_LEN);
            if (saveBookings(list, count)
                && setVehicleStatus(list[index].vehicleId, V_AVAILABLE))
                printf("Booking cancelled.\n");
        }
    }
    free(list);
}

void customerMenu(void)
{
    int choice;
    do {
        printf("\n--- Customer Menu ---\n");
        printf("1. Browse available vehicles\n2. Cost estimate and booking\n");
        printf("3. My bookings\n4. Cancel booking\n0. Back\n");
        choice = readInt("Choice: ", 0, 4);
        switch (choice) {
            case 1: showVehicles(1); pauseScreen(); break;
            case 2: estimateAndBook(); pauseScreen(); break;
            case 3: myBookings(); pauseScreen(); break;
            case 4: cancelBooking(); pauseScreen(); break;
            default: break;
        }
    } while (choice != 0);
}

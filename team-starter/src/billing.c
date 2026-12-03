/* billing.c - Module 4: Billing and Cost Calculation
 * Works out rental cost, extra fees, discount, late charge and VAT,
 * saves bills to data/bills.csv and shows income reports.
 */

 #include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "billing.h"
#include "utils.h"

/* Charges (change the values here if needed) */
#define DRIVER_FEE_PER_DAY     800.0
#define INSURANCE_FEE_PER_DAY  300.0
#define LATE_MULTIPLIER        1.5     /* late day = 150% of daily rate */
#define DISCOUNT_MIN_DAYS      7
#define DISCOUNT_RATE          0.10    /* 10% discount on rental cost   */
#define VAT_RATE               0.05    /* 5% VAT (sample value)         */

#define BILL_FIELDS 16
#define BILL_HEADER "billId,bookingId,customer,regNo,type,returnDate,days,lateDays," \
                    "baseCost,driverFee,insuranceFee,discount,lateFee,damageFee,vat,total"

/* Array of structures: daily rate for each vehicle type */
typedef struct {
    char   type[TYPE_LEN];
    double rate;
} Rate;

static const Rate rateTable[] = {
    {"Car",      3000.0},
    {"SUV",      4500.0},
    {"Microbus", 5000.0},
    {"Bike",      800.0}
};

double getDailyRate(const char *type)
{
    int i;
    int n = sizeof(rateTable) / sizeof(rateTable[0]);

    for (i = 0; i < n; i++)
        if (equalsIgnoreCase(rateTable[i].type, type))
            return rateTable[i].rate;
    return 0.0;                         /* unknown type */
}

/* Input: bill->type, days, lateDays, damageFee. Fills all other amounts.
 * A pointer is used so the original structure is updated. */
void calculateBill(Bill *bill, int withDriver, int withInsurance)
{
    double rate = getDailyRate(bill->type);
    double subTotal;

    bill->baseCost     = rate * bill->days;
    bill->driverFee    = withDriver    ? DRIVER_FEE_PER_DAY    * bill->days : 0.0;
    bill->insuranceFee = withInsurance ? INSURANCE_FEE_PER_DAY * bill->days : 0.0;
    bill->discount     = (bill->days >= DISCOUNT_MIN_DAYS) ? bill->baseCost * DISCOUNT_RATE : 0.0;
    bill->lateFee      = rate * LATE_MULTIPLIER * bill->lateDays;

    /* A driver also works on late days. */
    if (withDriver)
        bill->driverFee += DRIVER_FEE_PER_DAY * bill->lateDays;

    subTotal = bill->baseCost + bill->driverFee + bill->insuranceFee
             - bill->discount + bill->lateFee + bill->damageFee;
    bill->vat   = subTotal * VAT_RATE;
    bill->total = subTotal + bill->vat;
}

static void printCharges(const Bill *b)
{
    printf("%-28s %12.2f\n", "Rental cost", b->baseCost);
    printf("%-28s %12.2f\n", "Driver fee", b->driverFee);
    printf("%-28s %12.2f\n", "Insurance fee", b->insuranceFee);
    printf("%-28s %12.2f\n", "Discount (-)", b->discount);
    printf("%-28s %12.2f\n", "Late return charge", b->lateFee);
    printf("%-28s %12.2f\n", "Damage fee", b->damageFee);
    printf("%-28s %12.2f\n", "VAT (5%)", b->vat);
    printf("-----------------------------------------\n");
    printf("%-28s %12.2f\n", "TOTAL (BDT)", b->total);
    printf("=========================================\n");
}

void showEstimate(const char *type, int days, int withDriver, int withInsurance)
{
    Bill bill;

    memset(&bill, 0, sizeof(bill));     /* all amounts start from 0 */
    copyText(bill.type, type, TYPE_LEN);
    bill.days = days;
    calculateBill(&bill, withDriver, withInsurance);

    printf("\n=========================================\n");
    printf("            COST ESTIMATE\n");
    printf("=========================================\n");
    printf("Type: %s | Rate/day: %.2f | Days: %d\n\n", type, getDailyRate(type), days);
    printCharges(&bill);
    printf("Late return or damage charges are added later.\n");
}

static void printBill(const Bill *b)
{
    printf("\n=========================================\n");
    printf("          VEHICLE RENTAL BILL\n");
    printf("=========================================\n");
    printf("Bill ID     : %d\n", b->billId);
    printf("Booking ID  : %d\n", b->bookingId);
    printf("Customer    : %s\n", b->customer);
    printf("Vehicle     : %s (%s)\n", b->regNo, b->type);
    printf("Return date : %s\n", b->returnDate);
    printf("Days booked : %d    Late days: %d\n", b->days, b->lateDays);
    printf("-----------------------------------------\n");
    printCharges(b);
}

/* Reads all bills into a dynamic array. The caller must free() it. */
static int loadBills(Bill **list)
{
    char path[200], line[LINE_LEN];
    char *f[BILL_FIELDS];
    int count = 0, capacity = 0;
    FILE *fp;

    *list = NULL;
    dataPath("bills.csv", path, sizeof(path));
    fp = fopen(path, "r");
    if (fp == NULL)
        return 0;
    if (fgets(line, sizeof(line), fp) == NULL) {
        fclose(fp);
        return 0;
    }
    while (fgets(line, sizeof(line), fp) != NULL) {
        Bill *b;
        if (splitCSV(line, f, BILL_FIELDS) != BILL_FIELDS)
            continue;
        *list = growArray(*list, count, &capacity, sizeof(Bill));
        b = &(*list)[count++];
        b->billId = atoi(f[0]);
        b->bookingId = atoi(f[1]);
        copyText(b->customer, f[2], sizeof(b->customer));
        copyText(b->regNo, f[3], sizeof(b->regNo));
        copyText(b->type, f[4], sizeof(b->type));
        copyText(b->returnDate, f[5], sizeof(b->returnDate));
        b->days = atoi(f[6]);
        b->lateDays = atoi(f[7]);
        b->baseCost = atof(f[8]);
        b->driverFee = atof(f[9]);
        b->insuranceFee = atof(f[10]);
        b->discount = atof(f[11]);
        b->lateFee = atof(f[12]);
        b->damageFee = atof(f[13]);
        b->vat = atof(f[14]);
        b->total = atof(f[15]);
    }
    fclose(fp);
    return count;
}

/* Adds one bill at the end of the CSV file (append mode). */
static int appendBill(const Bill *b)
{
    char path[200];
    FILE *fp;

    dataPath("bills.csv", path, sizeof(path));
    fp = fopen(path, "a");
    if (fp == NULL) {
        printf("Error: cannot save bill (close bills.csv if open in Excel).\n");
        return 0;
    }
    fseek(fp, 0, SEEK_END);
    if (ftell(fp) == 0)                 /* new file: write header */
        fprintf(fp, "%s\n", BILL_HEADER);
    fprintf(fp, "%d,%d,%s,%s,%s,%s,%d,%d,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f\n",
            b->billId, b->bookingId, b->customer, b->regNo, b->type, b->returnDate,
            b->days, b->lateDays, b->baseCost, b->driverFee, b->insuranceFee,
            b->discount, b->lateFee, b->damageFee, b->vat, b->total);
    return fclose(fp) == 0;
}

/* Called by the return module. Returns 1 if the bill is saved. */
int generateBill(const Booking *booking, const Vehicle *vehicle,
                 const char *returnDate, int lateDays, double damageFee)
{
    Bill bill, *list;
    int count, i, maxId = 0;

    if (getDailyRate(vehicle->type) <= 0) {
        printf("Error: no rate found for type '%s'.\n", vehicle->type);
        return 0;
    }
    count = loadBills(&list);
    for (i = 0; i < count; i++) {
        if (list[i].bookingId == booking->id) {
            printf("A bill already exists for this booking (Bill ID %d).\n", list[i].billId);
            free(list);
            return 0;
        }
        if (list[i].billId > maxId)
            maxId = list[i].billId;
    }
    free(list);

    memset(&bill, 0, sizeof(bill));
    bill.billId = maxId + 1;
    bill.bookingId = booking->id;
    copyText(bill.customer, booking->customer, sizeof(bill.customer));
    copyText(bill.regNo, vehicle->regNo, sizeof(bill.regNo));
    copyText(bill.type, vehicle->type, sizeof(bill.type));
    copyText(bill.returnDate, returnDate, sizeof(bill.returnDate));
    bill.days = booking->days;
    bill.lateDays = lateDays;
    bill.damageFee = damageFee;
    calculateBill(&bill, booking->withDriver, booking->withInsurance);

    if (!appendBill(&bill))
        return 0;
    printBill(&bill);
    return 1;
}

static void viewAllBills(void)
{
    Bill *list;
    int count = loadBills(&list);
    int i;

    printf("\n%-5s %-7s %-20s %-14s %-11s %12s\n",
           "Bill", "Booking", "Customer", "Reg No", "Returned", "Total");
    printf("--------------------------------------------------------------------------\n");
    for (i = 0; i < count; i++)
        printf("%-5d %-7d %-20s %-14s %-11s %12.2f\n", list[i].billId, list[i].bookingId,
               list[i].customer, list[i].regNo, list[i].returnDate, list[i].total);
    if (count == 0)
        printf("No bill yet.\n");
    free(list);
}

static void searchBill(void)
{
    Bill *list;
    int id = readInt("Enter Bill ID: ", 1, 100000);
    int count = loadBills(&list);
    int i, found = 0;

    for (i = 0; i < count; i++) {
        if (list[i].billId == id) {
            printBill(&list[i]);
            found = 1;
            break;
        }
    }
    if (!found)
        printf("Bill not found.\n");
    free(list);
}

static void incomeReport(void)
{
    Bill *list;
    int count = loadBills(&list);
    int i;
    double total = 0, late = 0, damage = 0, vat = 0;

    for (i = 0; i < count; i++) {
        total  += list[i].total;
        late   += list[i].lateFee;
        damage += list[i].damageFee;
        vat    += list[i].vat;
    }
    printf("\n------------- INCOME REPORT -------------\n");
    printf("%-28s %12d\n", "Total bills", count);
    printf("%-28s %12.2f\n", "Late charges", late);
    printf("%-28s %12.2f\n", "Damage fees", damage);
    printf("%-28s %12.2f\n", "VAT collected", vat);
    printf("%-28s %12.2f\n", "Total billed (with VAT)", total);
    free(list);
}

void billingAdminMenu(void)
{
    int choice;
    do {
        printf("\n--- Billing ---\n");
        printf("1. View all bills\n2. Search bill by ID\n3. Income report\n0. Back\n");
        choice = readInt("Choice: ", 0, 3);
        switch (choice) {
            case 1: viewAllBills(); pauseScreen(); break;
            case 2: searchBill(); pauseScreen(); break;
            case 3: incomeReport(); pauseScreen(); break;
            default: break;
        }
    } while (choice != 0);
}
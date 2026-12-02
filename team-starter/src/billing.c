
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


int generateBill(const Booking *booking, const Vehicle *vehicle,
                 const char *returnDate, int lateDays, double damageFee)
{
    (void)booking; (void)vehicle; (void)returnDate; (void)lateDays; (void)damageFee;
    return 0;
}

void billingAdminMenu(void)
{
    printf("Billing module is not added yet.\n");
}
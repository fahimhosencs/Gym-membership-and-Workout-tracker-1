#include "membership.h"
#include "member.h"
#include "utils.h"
#include "fileio.h"
#include <math.h>
#include <limits.h>


/* Append a payment transaction and roll back the in-memory ledger on write failure. */
bool addPaymentRecord(GymSystem *sys, int memberId, double amount,
                      Date date, PlanType plan, const char *note) {
    PaymentRecord record;
    if (!sys || sys->paymentCount < 0 || sys->paymentCount >= MAX_PAYMENTS ||
        sys->nextPaymentId <= 0 || sys->nextPaymentId == INT_MAX ||
        memberId <= 0 || !isfinite(amount) || amount < 0.0 ||
        plan < PLAN_MONTHLY || plan > PLAN_YEARLY || !isValidDate(date)) {
        return false;
    }

    memset(&record, 0, sizeof(record));
    record.paymentId = sys->nextPaymentId;
    record.memberId = memberId;
    record.amount = amount;
    record.date = date;
    record.plan = plan;
    if (note) {
        strncpy(record.note, note, sizeof(record.note) - 1);
        record.note[sizeof(record.note) - 1] = '\0';
    }

    sys->payments[sys->paymentCount++] = record;
    sys->nextPaymentId++;
    if (!saveMemberAndPaymentsAtomically(sys)) {
        sys->paymentCount--;
        sys->nextPaymentId--;
        return false;
    }
    return true;
}

/* Fixed plan catalogue */
static const PlanInfo PLAN_CATALOGUE[] = {
    { PLAN_MONTHLY,     "Monthly",      1,  30.00 },
    { PLAN_QUARTERLY,   "Quarterly",    3,  80.00 },
    { PLAN_HALF_YEARLY, "Half-Yearly",  6, 150.00 },
    { PLAN_YEARLY,      "Yearly",      12, 270.00 }
};

const PlanInfo* getPlanInfo(PlanType type) {
    for (size_t i = 0; i < sizeof(PLAN_CATALOGUE) / sizeof(PLAN_CATALOGUE[0]); i++) {
        if (PLAN_CATALOGUE[i].type == type) {
            return &PLAN_CATALOGUE[i];
        }
    }
    return &PLAN_CATALOGUE[0];
}

const char* getPlanName(PlanType type) {
    return getPlanInfo(type)->name;
}

double getPlanFee(PlanType type) {
    return getPlanInfo(type)->fee;
}

int getPlanDuration(PlanType type) {
    return getPlanInfo(type)->durationMonths;
}

void displayAvailablePlans(void) {
    printf("---------------- Available Plans ----------------\n");
    for (size_t i = 0; i < sizeof(PLAN_CATALOGUE) / sizeof(PLAN_CATALOGUE[0]); i++) {
        printf(" %d. %-12s - %2d Month(s) - $%.2f\n",
               PLAN_CATALOGUE[i].type,
               PLAN_CATALOGUE[i].name,
               PLAN_CATALOGUE[i].durationMonths,
               PLAN_CATALOGUE[i].fee);
    }
    printf("-------------------------------------------------\n");
}

/* Calculate expiry date based on plan duration in months */
Date calculateExpiryDate(Date startDate, PlanType plan) {
    int months = getPlanDuration(plan);
    return addMonthsToDate(startDate, months);
}

/* Evaluate membership status against today's date */
MembershipStatus getMembershipStatus(Date expiryDate) {
    Date today = getCurrentDate();
    int cmp = compareDates(expiryDate, today);
    if (cmp < 0) {
        return STATUS_EXPIRED;
    }
    int remainingDays = daysBetweenDates(today, expiryDate);
    if (remainingDays <= 7) {
        return STATUS_EXPIRING_SOON;
    }
    return STATUS_ACTIVE;
}

const char* getStatusString(MembershipStatus status) {
    switch (status) {
        case STATUS_ACTIVE: return "Active";
        case STATUS_EXPIRING_SOON: return "Expiring Soon";
        case STATUS_EXPIRED: return "Expired";
        default: return "Unknown";
    }
}

/* Renew or upgrade membership */
void renewOrUpgradeMembershipUI(GymSystem *sys) {
    clearScreen();
    printf("==================================================\n");
    printf("            RENEW / UPGRADE MEMBERSHIP            \n");
    printf("==================================================\n");

    int id = getIntInput("Enter Member ID: ", 1, 999999);
    Member *m = getMemberById(sys, id);
    if (!m) {
        printf("\n[-] Member ID %d not found.\n", id);
        pauseScreen();
        return;
    }

    displayMemberCard(m);

    printf("\nChoose Action:\n");
    printf(" 1. Renew current plan (%s)\n", getPlanName(m->plan));
    printf(" 2. Upgrade / Switch plan\n");
    printf(" 3. Cancel\n");

    int act = getIntInput("Choice (1-3): ", 1, 3);
    if (act == 3) return;

    PlanType selectedPlan = m->plan;
    if (act == 2) {
        displayAvailablePlans();
        int pChoice = getIntInput("Select New Plan (1-4): ", 1, 4);
        selectedPlan = (PlanType)pChoice;
    }

    Date today = getCurrentDate();
    Date newStartDate;

    /* If still active, extend from current expiry date; if expired, start from today */
    if (compareDates(m->expiryDate, today) > 0) {
        newStartDate = m->expiryDate;
        printf("\n[*] Existing plan is still active. Extension will begin from current expiry date.\n");
    } else {
        newStartDate = today;
        printf("\n[*] Membership expired. Renewal period starts today.\n");
    }

    Date newExpiry = calculateExpiryDate(newStartDate, selectedPlan);
    double fee = getPlanFee(selectedPlan);

    printf("\nRenewal Summary:\n");
    printf(" Selected Plan : %s ($%.2f)\n", getPlanName(selectedPlan), fee);
    char startStr[16], endStr[16];
    formatDate(newStartDate, startStr);
    formatDate(newExpiry, endStr);
    printf(" Effective From: %s\n", startStr);
    printf(" Valid Until   : %s\n", endStr);

    printf("\nConfirm payment of $%.2f?\n 1. Yes, process payment\n 2. Cancel\n", fee);
    int confirm = getIntInput("Choice (1-2): ", 1, 2);
    if (confirm == 1) {
        Member previousMember = *m;
        m->plan = selectedPlan;
        m->expiryDate = newExpiry;
        m->lastPaymentAmount = fee;
        m->lastPaymentDate = today;

        if (!addPaymentRecord(sys, m->id, fee, today, selectedPlan, "Membership renewal")) {
            *m = previousMember;
            /* The atomic helper already rolls persistent files back on failure.
               Do not issue a standalone save here: it could bypass recovery. */
            printf("\n[-] Could not save the renewal and payment. Previous membership details were restored.\n");
            pauseScreen();
            return;
        }
        printf("\n[+] Membership successfully renewed/upgraded!\n");
        displayMemberCard(m);
    } else {
        printf("\n[*] Transaction cancelled.\n");
    }

    pauseScreen();
}

/* View members categorized by active, expiring soon, or expired */
void viewMembershipsByStatusUI(const GymSystem *sys) {
    clearScreen();
    printf("==================================================\n");
    printf("             MEMBERSHIP STATUS FILTER             \n");
    printf("==================================================\n");
    printf(" 1. View Active Memberships\n");
    printf(" 2. View Memberships Expiring Soon (Within 7 Days)\n");
    printf(" 3. View Expired Memberships\n");
    printf(" 4. Back to Menu\n");
    printNavigationOptions();
    printf("--------------------------------------------------\n");

    int choice = getMenuChoice("Select Filter (1-4, 0 or 9): ", 1, 4);
    if (choice == -1) return;
    if (choice == -2) { navigationRequest = 2; return; }
    if (choice == 4) return;

    MembershipStatus targetStatus;
    const char *title;
    if (choice == 1) {
        targetStatus = STATUS_ACTIVE;
        title = "ACTIVE MEMBERS";
    } else if (choice == 2) {
        targetStatus = STATUS_EXPIRING_SOON;
        title = "EXPIRING SOON MEMBERS";
    } else {
        targetStatus = STATUS_EXPIRED;
        title = "EXPIRED MEMBERS";
    }

    clearScreen();
    printf("========================================================================================\n");
    printf("                                %s\n", title);
    printf("========================================================================================\n");

    int count = 0;
    for (int i = 0; i < sys->memberCount; i++) {
        if (sys->members[i].isActive && getMembershipStatus(sys->members[i].expiryDate) == targetStatus) {
            if (count == 0) {
                printf("+-------+----------------------+--------------+--------------+------------+------------+---------------+\n");
                printf("| ID    | Name                 | Phone        | Plan         | Joined     | Expiry     | Status        |\n");
                printf("+-------+----------------------+--------------+--------------+------------+------------+---------------+\n");
            }
            displayMemberRow(&sys->members[i]);
            count++;
        }
    }

    if (count > 0) {
        printf("+-------+----------------------+--------------+--------------+------------+------------+---------------+\n");
        printf("Total: %d member(s)\n", count);
    } else {
        printf("No records found for this status filter.\n");
    }

    pauseScreen();
}

/* Record a manual payment / fee adjustment */
void recordPaymentUI(GymSystem *sys) {
    clearScreen();
    printf("==================================================\n");
    printf("              RECORD PAYMENT / FEE                \n");
    printf("==================================================\n");

    int id = getIntInput("Enter Member ID: ", 1, 999999);
    Member *m = getMemberById(sys, id);
    if (!m) {
        printf("\n[-] Member ID %d not found.\n", id);
        pauseScreen();
        return;
    }

    displayMemberCard(m);
    double amount = getDoubleInput("Enter Payment Amount ($): ", 0.0, 100000.0);
    Date paymentDate;
    getDateInput("Payment Date", &paymentDate);

    Member previousMember = *m;
    m->lastPaymentAmount = amount;
    m->lastPaymentDate = paymentDate;
    if (!addPaymentRecord(sys, m->id, amount, paymentDate, m->plan, "Manual payment")) {
        *m = previousMember;
        /* The atomic helper already rolls persistent files back on failure. */
        printf("\n[-] Could not save the payment. Previous member payment details were restored.\n");
        pauseScreen();
        return;
    }

    printf("\n[+] Payment of $%.2f recorded successfully for Member %s (ID %d)!\n", amount, m->name, m->id);
    pauseScreen();
}

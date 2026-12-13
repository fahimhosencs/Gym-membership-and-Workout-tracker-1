#include "member.h"
#include "membership.h"
#include "utils.h"
#include "fileio.h"
#include <ctype.h>
#include <limits.h>

/* Lookup member index by ID */
int findMemberIndexById(const GymSystem *sys, int id) {
    if (!sys || sys->memberCount < 0 || sys->memberCount > MAX_MEMBERS) return -1;
    for (int i = 0; i < sys->memberCount; i++) {
        if (sys->members[i].id == id && sys->members[i].isActive) {
            return i;
        }
    }
    return -1;
}

/* Get pointer to Member by ID */
Member* getMemberById(GymSystem *sys, int id) {
    int idx = findMemberIndexById(sys, id);
    if (idx != -1) {
        return &sys->members[idx];
    }
    return NULL;
}

/* Const pointer lookup */
const Member* getMemberByIdConst(const GymSystem *sys, int id) {
    int idx = findMemberIndexById(sys, id);
    if (idx != -1) {
        return &sys->members[idx];
    }
    return NULL;
}

/* Display formatted member summary card */
void displayMemberCard(const Member *m) {
    if (!m) return;
    char joinStr[16], expiryStr[16];
    formatDate(m->joinDate, joinStr);
    formatDate(m->expiryDate, expiryStr);
    MembershipStatus status = getMembershipStatus(m->expiryDate);

    printf("--------------------------------------------------\n");
    printf(" Member ID      : %d\n", m->id);
    printf(" Full Name      : %s\n", m->name);
    printf(" Age / Gender   : %d / %s\n", m->age, m->gender);
    printf(" Phone Number   : %s\n", m->phone);
    printf(" Address        : %s\n", m->address);
    printf(" Plan           : %s\n", getPlanName(m->plan));
    printf(" Join Date      : %s\n", joinStr);
    printf(" Expiry Date    : %s\n", expiryStr);
    printf(" Status         : %s\n", getStatusString(status));
    printf(" Last Payment   : $%.2f\n", m->lastPaymentAmount);
    printf("--------------------------------------------------\n");
}

/* Display single row for table view */
void displayMemberRow(const Member *m) {
    if (!m) return;
    char joinStr[12], expStr[12];
    formatDate(m->joinDate, joinStr);
    formatDate(m->expiryDate, expStr);
    MembershipStatus status = getMembershipStatus(m->expiryDate);

    printf("| %-5d | %-20.20s | %-12.12s | %-12.12s | %-10s | %-10s | %-13s |\n",
           m->id, m->name, m->phone, getPlanName(m->plan), joinStr, expStr, getStatusString(status));
}

/* Add a new member */
void addMemberUI(GymSystem *sys) {
    if (!sys) {
        printf("[-] Error: Invalid system data.\n");
        return;
    }
    if (sys->memberCount < 0 || sys->memberCount >= MAX_MEMBERS || sys->nextMemberId <= 0 ||
        sys->nextMemberId == INT_MAX) {
        printf("\n[-] Error: Member capacity reached (%d max).\n", MAX_MEMBERS);
        pauseScreen();
        return;
    }

    clearScreen();
    printf("==================================================\n");
    printf("             REGISTER NEW GYM MEMBER              \n");
    printf("==================================================\n");

    Member newMember;
    memset(&newMember, 0, sizeof(Member));
    newMember.id = sys->nextMemberId;

    printf("Generated Member ID: %d\n\n", newMember.id);

    getStringInput("Enter Full Name: ", newMember.name, sizeof(newMember.name), false);
    newMember.age = getIntInput("Enter Age (12 - 100): ", 12, 100);

    printf("Select Gender:\n 1. Male\n 2. Female\n 3. Other\n");
    int gChoice = getIntInput("Choice (1-3): ", 1, 3);
    if (gChoice == 1) strcpy(newMember.gender, "Male");
    else if (gChoice == 2) strcpy(newMember.gender, "Female");
    else strcpy(newMember.gender, "Other");

    getStringInput("Enter Phone Number: ", newMember.phone, sizeof(newMember.phone), false);
    getStringInput("Enter Address: ", newMember.address, sizeof(newMember.address), false);

    printf("\nMembership Join Date:\n");
    getDateInput("Join Date", &newMember.joinDate);

    printf("\n");
    displayAvailablePlans();
    int pChoice = getIntInput("Select Plan (1-4): ", 1, 4);
    newMember.plan = (PlanType)pChoice;
    newMember.expiryDate = calculateExpiryDate(newMember.joinDate, newMember.plan);
    newMember.lastPaymentAmount = getPlanFee(newMember.plan);
    newMember.lastPaymentDate = newMember.joinDate;
    newMember.isActive = 1;

    sys->members[sys->memberCount] = newMember;
    sys->memberCount++;
    sys->nextMemberId++;

    if (!addPaymentRecord(sys, newMember.id, newMember.lastPaymentAmount,
                          newMember.lastPaymentDate, newMember.plan, "Initial membership payment")) {
        sys->memberCount--;
        sys->nextMemberId--;
        memset(&sys->members[sys->memberCount], 0, sizeof(Member));
        printf("\n[-] Could not save the member and initial payment. Registration was cancelled.\n");
        pauseScreen();
        return;
    }

    printf("\n[+] Member registered successfully!\n");
    displayMemberCard(&newMember);
    pauseScreen();
}

/* View all registered members */
void viewAllMembersUI(const GymSystem *sys) {
    if (!sys || sys->memberCount < 0 || sys->memberCount > MAX_MEMBERS) {
        printf("[-] Invalid member data.\n");
        pauseScreen();
        return;
    }
    clearScreen();
    printf("========================================================================================\n");
    printf("                                   ALL REGISTERED MEMBERS                               \n");
    printf("========================================================================================\n");

    int activeCount = 0;
    for (int i = 0; i < sys->memberCount; i++) {
        if (sys->members[i].isActive) {
            activeCount++;
        }
    }

    if (activeCount == 0) {
        printf("No active members found.\n");
        pauseScreen();
        return;
    }

    printf("+-------+----------------------+--------------+--------------+------------+------------+---------------+\n");
    printf("| ID    | Name                 | Phone        | Plan         | Joined     | Expiry     | Status        |\n");
    printf("+-------+----------------------+--------------+--------------+------------+------------+---------------+\n");

    for (int i = 0; i < sys->memberCount; i++) {
        if (sys->members[i].isActive) {
            displayMemberRow(&sys->members[i]);
        }
    }
    printf("+-------+----------------------+--------------+--------------+------------+------------+---------------+\n");
    printf("Total Members: %d\n", activeCount);
    pauseScreen();
}

/* Case-insensitive string search helper */
static bool stringContainsCaseInsensitive(const char *haystack, const char *needle) {
    if (!haystack || !needle) return false;
    char h[128], n[128];
    strncpy(h, haystack, sizeof(h) - 1);
    h[sizeof(h) - 1] = '\0';
    strncpy(n, needle, sizeof(n) - 1);
    n[sizeof(n) - 1] = '\0';

    for (int i = 0; h[i]; i++) h[i] = (char)tolower((unsigned char)h[i]);
    for (int i = 0; n[i]; i++) n[i] = (char)tolower((unsigned char)n[i]);

    return (strstr(h, n) != NULL);
}

/* Search member by ID or by Name */
void searchMemberUI(const GymSystem *sys) {
    if (!sys || sys->memberCount < 0 || sys->memberCount > MAX_MEMBERS) {
        printf("[-] Invalid member data.\n");
        pauseScreen();
        return;
    }
    clearScreen();
    printf("==================================================\n");
    printf("                  SEARCH MEMBERS                  \n");
    printf("==================================================\n");
    printf(" 1. Search by Member ID\n");
    printf(" 2. Search by Name (or keyword)\n");
    printf(" 3. Back to Menu\n");
    printNavigationOptions();
    printf("--------------------------------------------------\n");

    int choice = getMenuChoice("Select Option (1-3, 0 or 9): ", 1, 3);
    if (choice == -1) return;
    if (choice == -2) { navigationRequest = 2; return; }
    if (choice == 3) return;

    if (choice == 1) {
        int id = getIntInput("Enter Member ID: ", 1, 999999);
        const Member *m = getMemberByIdConst(sys, id);
        if (m) {
            printf("\n[+] Member Found:\n");
            displayMemberCard(m);
        } else {
            printf("\n[-] Member ID %d not found.\n", id);
        }
    } else if (choice == 2) {
        char keyword[64];
        getStringInput("Enter name to search: ", keyword, sizeof(keyword), false);
        bool hasSearchText = false;
        for (size_t i = 0; keyword[i] != '\0'; ++i) {
            if (!isspace((unsigned char)keyword[i])) {
                hasSearchText = true;
                break;
            }
        }
        if (!hasSearchText) {
            printf("\n[-] Please enter a non-empty name or keyword.\n");
            pauseScreen();
            return;
        }

        int found = 0;
        for (int i = 0; i < sys->memberCount; i++) {
            if (sys->members[i].isActive && stringContainsCaseInsensitive(sys->members[i].name, keyword)) {
                if (found == 0) {
                    printf("\nResults matching '%s':\n", keyword);
                    printf("+-------+----------------------+--------------+--------------+------------+------------+---------------+\n");
                    printf("| ID    | Name                 | Phone        | Plan         | Joined     | Expiry     | Status        |\n");
                    printf("+-------+----------------------+--------------+--------------+------------+------------+---------------+\n");
                }
                displayMemberRow(&sys->members[i]);
                found++;
            }
        }
        if (found > 0) {
            printf("+-------+----------------------+--------------+--------------+------------+------------+---------------+\n");
            printf("Found %d matching member(s).\n", found);
        } else {
            printf("\n[-] No members found matching '%s'.\n", keyword);
        }
    }

    pauseScreen();
}

/* Update member information */
void updateMemberUI(GymSystem *sys) {
    if (!sys || sys->memberCount < 0 || sys->memberCount > MAX_MEMBERS) {
        printf("[-] Invalid member data.\n");
        pauseScreen();
        return;
    }
    clearScreen();
    printf("==================================================\n");
    printf("              UPDATE MEMBER DETAILS               \n");
    printf("==================================================\n");

    int id = getIntInput("Enter Member ID to update: ", 1, 999999);
    Member *m = getMemberById(sys, id);
    if (!m) {
        printf("\n[-] Member ID %d not found.\n", id);
        pauseScreen();
        return;
    }

    printf("\nCurrent Details:\n");
    displayMemberCard(m);

    printf("\nChoose what to update:\n");
    printf(" 1. Name\n");
    printf(" 2. Age\n");
    printf(" 3. Phone Number\n");
    printf(" 4. Address\n");
    printf(" 5. Update All Personal Fields\n");
    printf(" 6. Cancel\n");

    int opt = getIntInput("Choice (1-6): ", 1, 6);
    if (opt == 6) return;

    Member previousMember = *m;
    if (opt == 1 || opt == 5) {
        getStringInput("New Name: ", m->name, sizeof(m->name), false);
    }
    if (opt == 2 || opt == 5) {
        m->age = getIntInput("New Age (12-100): ", 12, 100);
    }
    if (opt == 3 || opt == 5) {
        getStringInput("New Phone Number: ", m->phone, sizeof(m->phone), false);
    }
    if (opt == 4 || opt == 5) {
        getStringInput("New Address: ", m->address, sizeof(m->address), false);
    }

    if (!saveMembers(sys)) {
        *m = previousMember;
        printf("\n[-] Could not save member changes. Previous details were restored.\n");
        pauseScreen();
        return;
    }
    printf("\n[+] Member updated successfully!\n");
    displayMemberCard(m);
    pauseScreen();
}

/* Delete member (soft-delete) */
void deleteMemberUI(GymSystem *sys) {
    if (!sys || sys->memberCount < 0 || sys->memberCount > MAX_MEMBERS) {
        printf("[-] Invalid member data.\n");
        pauseScreen();
        return;
    }
    clearScreen();
    printf("==================================================\n");
    printf("                  DELETE MEMBER                   \n");
    printf("==================================================\n");

    int id = getIntInput("Enter Member ID to delete: ", 1, 999999);
    Member *m = getMemberById(sys, id);
    if (!m) {
        printf("\n[-] Member ID %d not found.\n", id);
        pauseScreen();
        return;
    }

    displayMemberCard(m);
    printf("\nAre you sure you want to delete this member?\n");
    printf(" 1. Yes, delete member\n");
    printf(" 2. Cancel\n");

    int confirm = getIntInput("Choice (1-2): ", 1, 2);
    if (confirm == 1) {
        int previousActiveState = m->isActive;
        m->isActive = 0;
        if (!saveMembers(sys)) {
            m->isActive = previousActiveState;
            printf("\n[-] Could not save deletion. The previous member status was restored.\n");
        } else {
            printf("\n[+] Member ID %d has been removed.\n", id);
        }
    } else {
        printf("\n[*] Deletion cancelled.\n");
    }
    pauseScreen();
}

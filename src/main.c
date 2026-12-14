#include "common.h"
#include "utils.h"
#include "fileio.h"
#include "auth.h"
#include "member.h"
#include "membership.h"
#include "workout.h"
#include "reports.h"

 
static void memberManagementMenu(GymSystem *sys) {
    while (1) {
        clearScreen();
        printf("==================================================\n");
        printf("            MEMBER MANAGEMENT MODULE              \n");
        printf("==================================================\n");
        printf(" 1. Register New Member\n");
        printf(" 2. View All Members\n");
        printf(" 3. Search Member (by ID or Name)\n");
        printf(" 4. Update Member Details\n");
        printf(" 5. Delete Member Record\n");
        printf(" 6. Back to Admin Menu\n");
        printf("\n--- Navigation ---\n 0. Previous Section\n 9. Main Menu\n");
        printf("==================================================\n");

        int choice = getMenuChoice("Select Option: ", 1, 6);
        if (choice == -1) return;
        if (choice == -2) { navigationRequest = 2; return; }
        switch (choice) {
            case 1: addMemberUI(sys); break;
            case 2: viewAllMembersUI(sys); break;
            case 3: searchMemberUI(sys); break;
            case 4: updateMemberUI(sys); break;
            case 5: deleteMemberUI(sys); break;
            case 6: return;
        }
        if (navigationRequest == 2) return;
        if (navigationRequest == 1) navigationRequest = 0;
    }
}

 
static void membershipPlansMenu(GymSystem *sys) {
    while (1) {
        clearScreen();
        printf("==================================================\n");
        printf("          MEMBERSHIP PLANS & PAYMENTS             \n");
        printf("==================================================\n");
        printf(" 1. View Available Membership Plans\n");
        printf(" 2. Renew or Upgrade a Membership\n");
        printf(" 3. Filter Members by Status (Active/Expiring/Expired)\n");
        printf(" 4. Record Payment / Adjust Fee\n");
        printf(" 5. Back to Admin Menu\n");
        printf("\n--- Navigation ---\n 0. Previous Section\n 9. Main Menu\n");
        printf("==================================================\n");

        int choice = getMenuChoice("Select Option: ", 1, 5);
        if (choice == -1) return;
        if (choice == -2) { navigationRequest = 2; return; }
        switch (choice) {
            case 1:
                clearScreen();
                displayAvailablePlans();
                pauseScreen();
                break;
            case 2: renewOrUpgradeMembershipUI(sys); break;
            case 3: viewMembershipsByStatusUI(sys); break;
            case 4: recordPaymentUI(sys); break;
            case 5: return;
        }
        if (navigationRequest == 2) return;
        if (navigationRequest == 1) navigationRequest = 0;
    }
}

 
static void workoutTrackerMenu(GymSystem *sys) {
    while (1) {
        clearScreen();
        printf("==================================================\n");
        printf("             WORKOUT TRACKER MODULE               \n");
        printf("==================================================\n");
        printf(" 1. Log Workout for a Member\n");
        printf(" 2. View Workout History (All or Filtered)\n");
        printf(" 3. View Personal Bests (PRs)\n");
        printf(" 4. Delete an Erroneous Workout Log\n");
        printf(" 5. Training Volume & Workload Report\n");
        printf(" 6. Back to Admin Menu\n");
        printf("\n--- Navigation ---\n 0. Previous Section\n 9. Main Menu\n");
        printf("==================================================\n");

        int choice = getMenuChoice("Select Option: ", 1, 6);
        if (choice == -1) return;
        if (choice == -2) { navigationRequest = 2; return; }
        switch (choice) {
            case 1: logWorkoutUI(sys, 0); break;
            case 2: viewWorkoutHistoryUI(sys, 0); break;
            case 3: viewPersonalBestsUI(sys, 0); break;
            case 4: deleteWorkoutLogUI(sys); break;
            case 5: viewTrainingVolumeReportUI(sys, 0); break;
            case 6: return;
        }
        if (navigationRequest == 2) return;
        if (navigationRequest == 1) navigationRequest = 0;
    }
}

 
static void memberPortalMenu(GymSystem *sys) {
    clearScreen();
    printf("==================================================\n");
    printf("               MEMBER SELF-PORTAL                 \n");
    printf("==================================================\n");

    int id = getIntInput("Enter Your Member ID: ", 1, 999999);
    Member *m = getMemberById(sys, id);
    if (!m) {
        printf("\n[-] Member ID %d not found in the gym database.\n", id);
        pauseScreen();
        return;
    }

     
    char phoneConfirm[32];
    getStringInput("Confirm registered phone number: ", phoneConfirm, sizeof(phoneConfirm), false);
    if (strcmp(phoneConfirm, m->phone) != 0) {
        printf("\n[-] Authentication failed: Phone number did not match.\n");
        pauseScreen();
        return;
    }

    while (1) {
        clearScreen();
        printf("==================================================\n");
        printf(" Welcome, %s (Member #%d)\n", m->name, m->id);
        printf("==================================================\n");
        printf(" 1. View My Profile & Expiry Status\n");
        printf(" 2. Log Today's Workout\n");
        printf(" 3. View My Workout History\n");
        printf(" 4. View My Personal Bests (PRs)\n");
        printf(" 5. Export My Fitness Report to File\n");
        printf(" 6. Logout to Main Menu\n");
        printf("\n--- Navigation ---\n 0. Previous Section\n 9. Main Menu\n");
        printf("==================================================\n");

        int choice = getMenuChoice("Select Option: ", 1, 6);
        if (choice == -1) return;
        if (choice == -2) return;
        switch (choice) {
            case 1:
                clearScreen();
                displayMemberCard(m);
                pauseScreen();
                break;
            case 2:
                logWorkoutUI(sys, m->id);
                break;
            case 3:
                viewWorkoutHistoryUI(sys, m->id);
                break;
            case 4:
                viewPersonalBestsUI(sys, m->id);
                break;
            case 5:
                exportMemberReportToFile(sys, m->id);
                break;
            case 6:
                return;
        }
        if (navigationRequest == 2) return;
        if (navigationRequest == 1) navigationRequest = 0;
    }
}

 
static void adminDashboard(GymSystem *sys) {
    while (1) {
        clearScreen();
        printf("==================================================\n");
        printf("              ADMINISTRATOR DASHBOARD             \n");
        printf("==================================================\n");
        printf(" 1. Member Management\n");
        printf(" 2. Membership Plans & Payments\n");
        printf(" 3. Workout Tracker\n");
        printf(" 4. Reports & Analytics\n");
        printf(" 5. Create Data Backup\n");
        printf(" 6. Change Admin Password\n");
        printf(" 7. Logout to Main Menu\n");
        printf(" 8. Restore Data Backup\n");
        printf(" 9. Export All Data to Readable TXT\n");
        printf("\n--- Navigation ---\n 0. Previous Section\n 9. Main Menu\n");
        printf("==================================================\n");

        int choice = getMenuChoice("Select Option: ", 1, 9);
        if (choice == -1 || choice == -2) return;
        switch (choice) {
            case 1: memberManagementMenu(sys); break;
            case 2: membershipPlansMenu(sys); break;
            case 3: workoutTrackerMenu(sys); break;
            case 4: reportsMenuUI(sys); break;
            case 5:
                clearScreen();
                createDataBackup();
                pauseScreen();
                break;
            case 6:
                clearScreen();
                changeAdminPassword();
                pauseScreen();
                break;
            case 7:
                return;
            case 9:
                clearScreen();
                if (exportAllDataToText(sys))
                    printf("[+] Readable database export created: data/data.txt\n");
                else
                    printf("[-] Data export failed. Check the data folder and file permissions.\n");
                pauseScreen();
                break;
            case 8:
                clearScreen();
                printf("WARNING: This replaces current members, workouts, and payments with the saved backup.\n");
                if (getIntInput("Enter 1 to confirm restore, 0 to cancel: ", 0, 1) == 1) {
                    if (restoreDataBackup(sys)) printf("[+] Backup restore completed.\n");
                    else printf("[-] Restore failed. Current data was preserved or recovery will run at next startup.\n");
                } else {
                    printf("Restore cancelled.\n");
                }
                pauseScreen();
                break;
        }
        if (navigationRequest == 2) { navigationRequest = 0; return; }
        if (navigationRequest == 1) navigationRequest = 0;
    }
}

 
int main(void) {
    static GymSystem systemState;
    memset(&systemState, 0, sizeof(systemState));

    initFileStorage();
    if (!initAdminPassword() && !setupAdminPassword()) {
        fprintf(stderr, "[-] Administrator password setup failed. Application startup stopped.\n");
        return EXIT_FAILURE;
    }

     
    if (!loadAllData(&systemState)) {
        fprintf(stderr, "[-] Database files are damaged or incomplete. Startup stopped to protect existing data. Restore a backup before continuing.\n");
        return EXIT_FAILURE;
    }

    while (1) {
        clearScreen();
        printf("==================================================\n");
        printf("         GYM MEMBERSHIP & WORKOUT TRACKER         \n");
        printf("            Project by: Council of Kangs          \n");
        printf("==================================================\n");
        printf(" 1. Admin Login\n");
        printf(" 2. Member Portal\n");
        printf(" 3. View Gym Plans & General Info\n");
        printf(" 4. Save All Data\n");
        printf(" 5. Save and Exit\n");
        printf("==================================================\n");

        int choice = getMenuChoice("Select Option (1-5): ", 1, 5);
        if (choice == -1 || choice == -2) break;
        if (choice == 1) {
            clearScreen();
            if (promptAdminLogin()) {
                pauseScreen();
                adminDashboard(&systemState);
            } else {
                pauseScreen();
            }
        } else if (choice == 2) {
            memberPortalMenu(&systemState);
            if (navigationRequest == 2) navigationRequest = 0;
        } else if (choice == 3) {
            clearScreen();
            printf("==================================================\n");
            printf("            COUNCIL OF KANGS FITNESS GYM          \n");
            printf("==================================================\n");
            displayAvailablePlans();
            printf("\nFeatures Available:\n");
            printf(" - Flexible plans with automatic expiry tracking\n");
            printf(" - Workout logging (Sets, Reps, Weight, Duration)\n");
            printf(" - Personal Best (PR) progress tracking\n");
            printf(" - Instant report export to text file\n");
            pauseScreen();
        } else if (choice == 4) {
            if (!saveAllData(&systemState)) {
                fprintf(stderr, "[-] One or more data files could not be saved. Please check the data folder.\n");
                return EXIT_FAILURE;
            }
            printf("\n[+] All gym records saved successfully.\n");
            printf("[*] You can continue using the system.\n");
            pauseScreen();
        } else if (choice == 5) {
            if (!saveAllData(&systemState)) {
                fprintf(stderr, "[-] One or more data files could not be saved. Please check the data folder.\n");
                return EXIT_FAILURE;
            }
            printf("\n[+] All gym records saved safely to disk.\n");
            printf("[*] Thank you for using Council of Kangs Gym Tracker! Goodbye.\n\n");
            break;
        }
    }

    return 0;
}

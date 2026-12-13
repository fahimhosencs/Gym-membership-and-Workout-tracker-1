#include "reports.h"
#include "member.h"
#include "membership.h"
#include "workout.h"
#include "utils.h"

/* Display gym-wide financial & operational statistics */
void viewOverallStatisticsUI(const GymSystem *sys) {
    clearScreen();
    printf("==================================================\n");
    printf("           GYM MANAGEMENT SYSTEM OVERVIEW         \n");
    printf("==================================================\n");

    int totalMembers = 0;
    int activeMembers = 0;
    int expiringSoonMembers = 0;
    int expiredMembers = 0;
    double totalRevenue = 0.0;
    int planCount[5] = {0};

    for (int i = 0; i < sys->memberCount; i++) {
        if (!sys->members[i].isActive) continue;
        totalMembers++;

        MembershipStatus st = getMembershipStatus(sys->members[i].expiryDate);
        if (st == STATUS_ACTIVE) activeMembers++;
        else if (st == STATUS_EXPIRING_SOON) expiringSoonMembers++;
        else if (st == STATUS_EXPIRED) expiredMembers++;

        if (sys->members[i].plan >= 1 && sys->members[i].plan <= 4) {
            planCount[sys->members[i].plan]++;
        }
    }

    for (int i = 0; i < sys->paymentCount; ++i) {
        totalRevenue += sys->payments[i].amount;
    }

    printf("Total Active Registered Members: %d\n", totalMembers);
    printf("--------------------------------------------------\n");
    printf(" Membership Breakdown:\n");
    printf("  - Active (Healthy)   : %d\n", activeMembers);
    printf("  - Expiring Soon (<=7d): %d\n", expiringSoonMembers);
    printf("  - Expired             : %d\n", expiredMembers);
    printf("--------------------------------------------------\n");
    printf(" Membership Distribution by Plan:\n");
    printf("  - Monthly             : %d\n", planCount[PLAN_MONTHLY]);
    printf("  - Quarterly           : %d\n", planCount[PLAN_QUARTERLY]);
    printf("  - Half-Yearly         : %d\n", planCount[PLAN_HALF_YEARLY]);
    printf("  - Yearly              : %d\n", planCount[PLAN_YEARLY]);
    printf("--------------------------------------------------\n");
    printf(" Total Recorded Payments (ledger): $%.2f\n", totalRevenue);
    printf(" Total Workouts Logged  : %d\n", sys->workoutCount);
    printf("==================================================\n");

    pauseScreen();
}

/* Individual member progress summary */
void viewMemberProgressReportUI(const GymSystem *sys, int memberId) {
    clearScreen();
    printf("==================================================\n");
    printf("              MEMBER PROGRESS REPORT              \n");
    printf("==================================================\n");

    if (memberId <= 0) {
        memberId = getIntInput("Enter Member ID: ", 1, 999999);
    }

    const Member *m = getMemberByIdConst(sys, memberId);
    if (!m) {
        printf("\n[-] Member ID %d not found.\n", memberId);
        pauseScreen();
        return;
    }

    displayMemberCard(m);

    int totalWorkouts = getMemberWorkoutCount(sys, memberId);
    double totalMinutes = getMemberTotalWorkoutMinutes(sys, memberId);
    double avgDuration = (totalWorkouts > 0) ? (totalMinutes / totalWorkouts) : 0.0;

    printf("\nFitness Progress Metrics:\n");
    printf(" Total Workout Sessions : %d\n", totalWorkouts);
    printf(" Total Time in Gym      : %.0f minutes (%.1f hours)\n", totalMinutes, totalMinutes / 60.0);
    printf(" Average Session Length : %.1f minutes\n", avgDuration);
    printf("--------------------------------------------------\n");

    viewPersonalBestsUI(sys, memberId);
}

/* Export overall system statistics to text file */
void exportGymSummaryReportToFile(const GymSystem *sys) {
    clearScreen();
    printf("==================================================\n");
    printf("          EXPORT GYM REPORT TO TEXT FILE          \n");
    printf("==================================================\n");

    const char *filename = "gym_summary_report.txt";
    FILE *fp = fopen(filename, "w");
    if (!fp) {
        printf("[-] Error opening file '%s' for writing.\n", filename);
        pauseScreen();
        return;
    }

    Date today = getCurrentDate();
    char todayStr[16];
    formatDate(today, todayStr);

    int totalMembers = 0, activeMembers = 0, expiringSoon = 0, expired = 0;
    double totalRevenue = 0.0;
    int planCount[5] = {0};

    for (int i = 0; i < sys->memberCount; i++) {
        if (!sys->members[i].isActive) continue;
        totalMembers++;

        MembershipStatus st = getMembershipStatus(sys->members[i].expiryDate);
        if (st == STATUS_ACTIVE) activeMembers++;
        else if (st == STATUS_EXPIRING_SOON) expiringSoon++;
        else if (st == STATUS_EXPIRED) expired++;

        if (sys->members[i].plan >= 1 && sys->members[i].plan <= 4) {
            planCount[sys->members[i].plan]++;
        }
    }

    for (int i = 0; i < sys->paymentCount; ++i) {
        totalRevenue += sys->payments[i].amount;
    }

    fprintf(fp, "========================================================================================\n");
    fprintf(fp, "                      COUNCIL OF KANGS - GYM MANAGEMENT SYSTEM REPORT                  \n");
    fprintf(fp, "                              Generated on: %s                                          \n", todayStr);
    fprintf(fp, "========================================================================================\n\n");

    fprintf(fp, "EXECUTIVE SUMMARY\n");
    fprintf(fp, "--------------------------------------------------\n");
    fprintf(fp, " Total Registered Members : %d\n", totalMembers);
    fprintf(fp, " Active Members           : %d\n", activeMembers);
    fprintf(fp, " Expiring Soon (<= 7 days): %d\n", expiringSoon);
    fprintf(fp, " Expired Memberships      : %d\n", expired);
    fprintf(fp, " Total Recorded Payments   : $%.2f\n", totalRevenue);
    fprintf(fp, " Total Workout Logs       : %d\n\n", sys->workoutCount);

    fprintf(fp, "MEMBERSHIP DISTRIBUTION\n");
    fprintf(fp, "--------------------------------------------------\n");
    fprintf(fp, " Monthly Plan     : %d\n", planCount[PLAN_MONTHLY]);
    fprintf(fp, " Quarterly Plan   : %d\n", planCount[PLAN_QUARTERLY]);
    fprintf(fp, " Half-Yearly Plan : %d\n", planCount[PLAN_HALF_YEARLY]);
    fprintf(fp, " Yearly Plan      : %d\n\n", planCount[PLAN_YEARLY]);

    fprintf(fp, "MEMBER ROSTER\n");
    fprintf(fp, "+-------+----------------------+--------------+--------------+------------+------------+---------------+\n");
    fprintf(fp, "| ID    | Name                 | Phone        | Plan         | Joined     | Expiry     | Status        |\n");
    fprintf(fp, "+-------+----------------------+--------------+--------------+------------+------------+---------------+\n");

    for (int i = 0; i < sys->memberCount; i++) {
        if (sys->members[i].isActive) {
            char joinStr[12], expStr[12];
            formatDate(sys->members[i].joinDate, joinStr);
            formatDate(sys->members[i].expiryDate, expStr);
            MembershipStatus status = getMembershipStatus(sys->members[i].expiryDate);

            fprintf(fp, "| %-5d | %-20.20s | %-12.12s | %-12.12s | %-10s | %-10s | %-13s |\n",
                   sys->members[i].id,
                   sys->members[i].name,
                   sys->members[i].phone,
                   getPlanName(sys->members[i].plan),
                   joinStr,
                   expStr,
                   getStatusString(status));
        }
    }
    fprintf(fp, "+-------+----------------------+--------------+--------------+------------+------------+---------------+\n");

    if (fclose(fp) != 0) {
        printf("[-] Report could not be fully written to '%s'.\n", filename);
        pauseScreen();
        return;
    }
    printf("[+] Report exported successfully to '%s'!\n", filename);
    pauseScreen();
}

/* Export individual member report to text file */
void exportMemberReportToFile(const GymSystem *sys, int memberId) {
    clearScreen();
    printf("==================================================\n");
    printf("         EXPORT MEMBER PROGRESS TO FILE           \n");
    printf("==================================================\n");

    if (memberId <= 0) {
        memberId = getIntInput("Enter Member ID: ", 1, 999999);
    }

    const Member *m = getMemberByIdConst(sys, memberId);
    if (!m) {
        printf("\n[-] Member ID %d not found.\n", memberId);
        pauseScreen();
        return;
    }

    char filename[64];
    int filenameLength = snprintf(filename, sizeof(filename), "member_report_%d.txt", m->id);
    if (filenameLength < 0 || (size_t)filenameLength >= sizeof(filename)) {
        printf("[-] Could not create a safe member report filename.\n");
        pauseScreen();
        return;
    }

    FILE *fp = fopen(filename, "w");
    if (!fp) {
        printf("[-] Error opening file '%s' for writing.\n", filename);
        pauseScreen();
        return;
    }

    char joinStr[16], expStr[16];
    formatDate(m->joinDate, joinStr);
    formatDate(m->expiryDate, expStr);

    fprintf(fp, "========================================================\n");
    fprintf(fp, "             INDIVIDUAL MEMBER FITNESS DOSSIER          \n");
    fprintf(fp, "========================================================\n\n");
    fprintf(fp, "MEMBER PROFILE\n");
    fprintf(fp, " Member ID    : %d\n", m->id);
    fprintf(fp, " Name         : %s\n", m->name);
    fprintf(fp, " Age / Gender : %d / %s\n", m->age, m->gender);
    fprintf(fp, " Phone        : %s\n", m->phone);
    fprintf(fp, " Address      : %s\n", m->address);
    fprintf(fp, " Plan         : %s\n", getPlanName(m->plan));
    fprintf(fp, " Joined On    : %s\n", joinStr);
    fprintf(fp, " Expiry Date  : %s\n", expStr);
    fprintf(fp, " Status       : %s\n\n", getStatusString(getMembershipStatus(m->expiryDate)));

    int totalWorkouts = getMemberWorkoutCount(sys, memberId);
    double totalMinutes = getMemberTotalWorkoutMinutes(sys, memberId);
    double avgDuration = (totalWorkouts > 0) ? (totalMinutes / totalWorkouts) : 0.0;

    fprintf(fp, "WORKOUT ANALYTICS\n");
    fprintf(fp, " Total Sessions  : %d\n", totalWorkouts);
    fprintf(fp, " Total Gym Time  : %.0f minutes (%.1f hours)\n", totalMinutes, totalMinutes / 60.0);
    fprintf(fp, " Average Session : %.1f minutes\n\n", avgDuration);

    fprintf(fp, "WORKOUT SESSION LOGS\n");
    fprintf(fp, "+--------+------------+----------------------+------+------+-----------+-------------+\n");
    fprintf(fp, "| Log ID | Date       | Exercise             | Sets | Reps | Weight kg | Duration    |\n");
    fprintf(fp, "+--------+------------+----------------------+------+------+-----------+-------------+\n");

    for (int i = 0; i < sys->workoutCount; i++) {
        const WorkoutLog *w = &sys->workouts[i];
        if (w->memberId == memberId) {
            char dStr[16];
            formatDate(w->date, dStr);
            fprintf(fp, "| %-6d | %-10s | %-20.20s | %-4d | %-4d | %-9.1f | %-7d min |\n",
                    w->workoutId, dStr, w->exerciseName, w->sets, w->reps, w->weight, w->duration);
        }
    }
    fprintf(fp, "+--------+------------+----------------------+------+------+-----------+-------------+\n");

    if (fclose(fp) != 0) {
        printf("[-] Member report could not be fully written to '%s'.\n", filename);
        pauseScreen();
        return;
    }
    printf("[+] Member dossier successfully exported to '%s'!\n", filename);
    pauseScreen();
}

/* Reports Menu UI */
void reportsMenuUI(const GymSystem *sys) {
    while (1) {
        clearScreen();
        printf("==================================================\n");
        printf("              REPORTS & STATISTICS                \n");
        printf("==================================================\n");
        printf(" 1. View Overall Gym Statistics & Revenue\n");
        printf(" 2. View Member Progress & Personal Bests\n");
        printf(" 3. Export Gym Summary Report to File\n");
        printf(" 4. Export Member Report to File\n");
        printf(" 5. Back to Admin Menu\n");
        printNavigationOptions();
        printf("==================================================\n");

        int choice = getMenuChoice("Select Option (1-5, 0 or 9): ", 1, 5);
        if (choice == -1) return;
        if (choice == -2) { navigationRequest = 2; return; }
        switch (choice) {
            case 1:
                viewOverallStatisticsUI(sys);
                break;
            case 2:
                viewMemberProgressReportUI(sys, 0);
                break;
            case 3:
                exportGymSummaryReportToFile(sys);
                break;
            case 4:
                exportMemberReportToFile(sys, 0);
                break;
            case 5:
                return;
        }
        if (navigationRequest == 2) return;
        if (navigationRequest == 1) navigationRequest = 0;
    }
}

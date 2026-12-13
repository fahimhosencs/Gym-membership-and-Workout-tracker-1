#include "workout.h"
#include "member.h"
#include "utils.h"
#include "fileio.h"
#include <ctype.h>
#include <limits.h>
#include <math.h>

/* Print a single workout table row */
void printWorkoutRow(const WorkoutLog *w) {
    if (!w) return;
    char dStr[16];
    formatDate(w->date, dStr);
    printf("| %-6d | %-10s | %-20.20s | %-4d | %-4d | %-9.1f | %-7d min |\n",
           w->workoutId, dStr, w->exerciseName, w->sets, w->reps, w->weight, w->duration);
}

/* Count total workouts for member */
int getMemberWorkoutCount(const GymSystem *sys, int memberId) {
    if (!sys || sys->workoutCount < 0 || sys->workoutCount > MAX_WORKOUTS) return 0;
    int count = 0;
    for (int i = 0; i < sys->workoutCount; i++) {
        if (sys->workouts[i].memberId == memberId) {
            count++;
        }
    }
    return count;
}

/* Calculate total workout duration in minutes */
double getMemberTotalWorkoutMinutes(const GymSystem *sys, int memberId) {
    if (!sys || sys->workoutCount < 0 || sys->workoutCount > MAX_WORKOUTS) return 0.0;
    double total = 0.0;
    for (int i = 0; i < sys->workoutCount; i++) {
        if (sys->workouts[i].memberId == memberId) {
            total += sys->workouts[i].duration;
        }
    }
    return total;
}

/* Calculate inclusive date-range workout analytics for one member.
   Training volume counts external load only: sets x reps x weight (kg). */
bool calculateMemberWorkoutAnalytics(const GymSystem *sys, int memberId,
                                     Date startDate, Date endDate,
                                     WorkoutAnalytics *analytics) {
    if (!sys || !analytics || memberId <= 0 ||
        sys->workoutCount < 0 || sys->workoutCount > MAX_WORKOUTS ||
        !isValidDate(startDate) || !isValidDate(endDate) ||
        compareDates(startDate, endDate) > 0) {
        return false;
    }

    memset(analytics, 0, sizeof(*analytics));

    /* One session means one unique workout date. The data model does not
       store a visit/session ID or time of day. */
    Date countedDates[MAX_WORKOUTS];
    int countedDateCount = 0;

    for (int i = 0; i < sys->workoutCount; ++i) {
        const WorkoutLog *workout = &sys->workouts[i];
        if (workout->memberId != memberId) continue;
        if (!isValidDate(workout->date) ||
            compareDates(workout->date, startDate) < 0 ||
            compareDates(workout->date, endDate) > 0) {
            continue;
        }

        /* Match the workout logger's accepted ranges and reject NaN/Inf. */
        if (workout->sets < 1 || workout->sets > 50 ||
            workout->reps < 1 || workout->reps > 500 ||
            !isfinite(workout->weight) || workout->weight < 0.0 ||
            workout->weight > 1000.0 ||
            workout->duration < 1 || workout->duration > 600) {
            continue;
        }

        bool dateAlreadyCounted = false;
        for (int j = 0; j < countedDateCount; ++j) {
            if (compareDates(countedDates[j], workout->date) == 0) {
                dateAlreadyCounted = true;
                break;
            }
        }
        if (!dateAlreadyCounted) {
            countedDates[countedDateCount++] = workout->date;
            analytics->sessions++;
        }

        analytics->totalSets += workout->sets;
        analytics->totalReps += (long long)workout->sets * workout->reps;
        analytics->totalMinutes += workout->duration;
        analytics->totalVolumeKg += (double)workout->sets *
                                    (double)workout->reps * workout->weight;
    }
    return true;
}

/* Show a member's training volume and workload for a selected date range. */
void viewTrainingVolumeReportUI(const GymSystem *sys, int memberId) {
    if (!sys || sys->workoutCount < 0 || sys->workoutCount > MAX_WORKOUTS) {
        printf("[-] Workout data is unavailable or invalid.\n");
        pauseScreen();
        return;
    }

    clearScreen();
    printf("==================================================\n");
    printf("          TRAINING VOLUME & WORKLOAD REPORT       \n");
    printf("==================================================\n");

    if (memberId <= 0) {
        memberId = getIntInput("Enter Member ID: ", 1, 999999);
    }
    const Member *member = getMemberByIdConst(sys, memberId);
    if (!member) {
        printf("\n[-] Member ID %d not found.\n", memberId);
        pauseScreen();
        return;
    }

    Date startDate, endDate;
    if (!getDateInput("Start Date (YYYY-MM-DD): ", &startDate) ||
        !getDateInput("End Date (YYYY-MM-DD): ", &endDate)) {
        printf("\n[-] Could not read the requested date range.\n");
        pauseScreen();
        return;
    }
    if (compareDates(startDate, endDate) > 0) {
        printf("\n[-] Start date must not be later than end date.\n");
        pauseScreen();
        return;
    }

    WorkoutAnalytics analytics;
    if (!calculateMemberWorkoutAnalytics(sys, memberId, startDate, endDate, &analytics)) {
        printf("\n[-] Could not calculate workout analytics for this date range.\n");
        pauseScreen();
        return;
    }

    char startText[16], endText[16];
    formatDate(startDate, startText);
    formatDate(endDate, endText);
    printf("\nMember: %s (ID: %d)\n", member->name, member->id);
    printf("Period: %s to %s (inclusive)\n", startText, endText);
    printf("--------------------------------------------------\n");
    printf(" Workout Days/Sessions  : %d\n", analytics.sessions);
    printf(" Total Sets              : %lld\n", analytics.totalSets);
    printf(" Total Repetitions       : %lld\n", analytics.totalReps);
    printf(" Total Training Time     : %lld minutes\n", analytics.totalMinutes);
    printf(" Weighted Training Volume: %.2f kg-reps\n", analytics.totalVolumeKg);
    if (analytics.sessions > 0) {
        printf(" Average Volume/Day     : %.2f kg-reps\n",
               analytics.totalVolumeKg / analytics.sessions);
    } else {
        printf(" No workout sessions found in this period.\n");
    }
    printf("--------------------------------------------------\n");
    printf("Note: A session is one unique workout date.\n");
    printf("Volume = sets x reps x external weight (kg).\n");
    printf("Bodyweight-only exercise load is not included.\n");
    pauseScreen();
}

/* Log a daily workout session */
void logWorkoutUI(GymSystem *sys, int memberId) {
    if (!sys || sys->workoutCount < 0 || sys->workoutCount >= MAX_WORKOUTS || sys->nextWorkoutId <= 0 ||
        sys->nextWorkoutId == INT_MAX) {
        printf("\n[-] Error: Workout log storage full (%d max).\n", MAX_WORKOUTS);
        pauseScreen();
        return;
    }

    clearScreen();
    printf("==================================================\n");
    printf("                 LOG DAILY WORKOUT                \n");
    printf("==================================================\n");

    if (memberId <= 0) {
        memberId = getIntInput("Enter Member ID: ", 1, 999999);
    }

    const Member *m = getMemberByIdConst(sys, memberId);
    if (!m) {
        printf("\n[-] Error: Member ID %d does not exist.\n", memberId);
        pauseScreen();
        return;
    }

    printf("Logging workout for: %s (ID: %d)\n\n", m->name, m->id);

    WorkoutLog entry;
    memset(&entry, 0, sizeof(WorkoutLog));
    entry.workoutId = sys->nextWorkoutId;
    entry.memberId = memberId;

    getStringInput("Exercise Name (e.g., Bench Press, Squat): ", entry.exerciseName, sizeof(entry.exerciseName), false);
    entry.sets = getIntInput("Number of Sets (1-50): ", 1, 50);
    entry.reps = getIntInput("Reps per Set (1-500): ", 1, 500);
    entry.weight = getDoubleInput("Weight in kg (0 for bodyweight): ", 0.0, 1000.0);
    entry.duration = getIntInput("Duration in minutes (1-600): ", 1, 600);
    getDateInput("Workout Date", &entry.date);

    sys->workouts[sys->workoutCount] = entry;
    sys->workoutCount++;
    sys->nextWorkoutId++;

    if (!saveWorkouts(sys)) {
        sys->workoutCount--;
        sys->nextWorkoutId--;
        printf("\n[-] Could not save workout. No record was added. Check data storage.\n");
        pauseScreen();
        return;
    }

    printf("\n[+] Workout recorded successfully! (Log ID: %d)\n", entry.workoutId);
    pauseScreen();
}

/* Case-insensitive string search helper */
static bool stringMatchCaseInsensitive(const char *s1, const char *s2) {
    if (!s1 || !s2) return false;
    char b1[128], b2[128];
    strncpy(b1, s1, sizeof(b1) - 1);
    b1[sizeof(b1) - 1] = '\0';
    strncpy(b2, s2, sizeof(b2) - 1);
    b2[sizeof(b2) - 1] = '\0';

    for (int i = 0; b1[i]; i++) b1[i] = (char)tolower((unsigned char)b1[i]);
    for (int i = 0; b2[i]; i++) b2[i] = (char)tolower((unsigned char)b2[i]);

    return (strstr(b1, b2) != NULL);
}

/* View workout logs with optional filters */
void viewWorkoutHistoryUI(const GymSystem *sys, int memberId) {
    if (!sys || sys->workoutCount < 0 || sys->workoutCount > MAX_WORKOUTS) {
        printf("[-] Workout data is unavailable or invalid.\n");
        pauseScreen();
        return;
    }
    clearScreen();
    printf("==================================================\n");
    printf("               VIEW WORKOUT HISTORY               \n");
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

    printf("Member: %s (ID: %d)\n", m->name, m->id);
    printf("--------------------------------------------------\n");
    printf(" 1. View All Workouts\n");
    printf(" 2. Filter by Specific Date\n");
    printf(" 3. Filter by Exercise Name\n");
    printf(" 4. Back to Menu\n");
    printNavigationOptions();
    printf("--------------------------------------------------\n");

    int filterOpt = getMenuChoice("Select Option (1-4, 0 or 9): ", 1, 4);
    if (filterOpt == -1) return;
    if (filterOpt == -2) { navigationRequest = 2; return; }
    if (filterOpt == 4) return;

    Date filterDate = {0};
    char filterEx[MAX_EXERCISE_LEN] = {0};

    if (filterOpt == 2) {
        getDateInput("Filter Date", &filterDate);
    } else if (filterOpt == 3) {
        getStringInput("Exercise Name to filter: ", filterEx, sizeof(filterEx), false);
    }

    clearScreen();
    printf("========================================================================================\n");
    printf(" Workout History for %s (ID %d)\n", m->name, m->id);
    printf("========================================================================================\n");

    int matchCount = 0;
    for (int i = 0; i < sys->workoutCount; i++) {
        const WorkoutLog *w = &sys->workouts[i];
        if (w->memberId != memberId) continue;

        if (filterOpt == 2 && compareDates(w->date, filterDate) != 0) {
            continue;
        }
        if (filterOpt == 3 && !stringMatchCaseInsensitive(w->exerciseName, filterEx)) {
            continue;
        }

        if (matchCount == 0) {
            printf("+--------+------------+----------------------+------+------+-----------+-------------+\n");
            printf("| Log ID | Date       | Exercise             | Sets | Reps | Weight kg | Duration    |\n");
            printf("+--------+------------+----------------------+------+------+-----------+-------------+\n");
        }
        printWorkoutRow(w);
        matchCount++;
    }

    if (matchCount > 0) {
        printf("+--------+------------+----------------------+------+------+-----------+-------------+\n");
        printf("Total Sessions Found: %d\n", matchCount);
    } else {
        printf("No workout logs found matching criteria.\n");
    }

    pauseScreen();
}

/* Portable case-insensitive equality check (avoids POSIX-only strcasecmp). */
static bool exerciseNamesEqual(const char *a, const char *b) {
    if (!a || !b) return false;
    while (*a && *b) {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) return false;
        ++a;
        ++b;
    }
    return *a == '\0' && *b == '\0';
}

/* Track and display Personal Bests (PRs) */
void viewPersonalBestsUI(const GymSystem *sys, int memberId) {
    if (!sys || sys->workoutCount < 0 || sys->workoutCount > MAX_WORKOUTS) {
        printf("[-] Workout data is unavailable or invalid.\n");
        pauseScreen();
        return;
    }
    clearScreen();
    printf("==================================================\n");
    printf("             PERSONAL BESTS (PR TRACKER)          \n");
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

    /* Collect unique exercises and find maximum weight lifted for each */
    char uniqueExercises[MAX_WORKOUTS][MAX_EXERCISE_LEN];
    double maxWeights[MAX_WORKOUTS];
    int maxReps[MAX_WORKOUTS];
    Date bestDates[MAX_WORKOUTS];
    int distinctCount = 0;

    for (int i = 0; i < sys->workoutCount; i++) {
        const WorkoutLog *w = &sys->workouts[i];
        if (w->memberId != memberId) continue;

        int foundIdx = -1;
        for (int k = 0; k < distinctCount; k++) {
            if (exerciseNamesEqual(uniqueExercises[k], w->exerciseName)) {
                foundIdx = k;
                break;
            }
        }

        if (foundIdx == -1) {
            if (distinctCount < MAX_WORKOUTS) {
                strncpy(uniqueExercises[distinctCount], w->exerciseName,
                        sizeof(uniqueExercises[distinctCount]) - 1);
                uniqueExercises[distinctCount][sizeof(uniqueExercises[distinctCount]) - 1] = '\0';
                maxWeights[distinctCount] = w->weight;
                maxReps[distinctCount] = w->reps;
                bestDates[distinctCount] = w->date;
                distinctCount++;
            }
        } else {
            if (w->weight > maxWeights[foundIdx] || 
               (w->weight == maxWeights[foundIdx] && w->reps > maxReps[foundIdx])) {
                maxWeights[foundIdx] = w->weight;
                maxReps[foundIdx] = w->reps;
                bestDates[foundIdx] = w->date;
            }
        }
    }

    printf("\nAthlete: %s (Member ID: %d)\n", m->name, m->id);
    if (distinctCount == 0) {
        printf("No workouts logged yet. Start lifting and tracking your PRs!\n");
        pauseScreen();
        return;
    }

    printf("+--------------------------------+-----------------+-----------+--------------+\n");
    printf("| Exercise Name                  | Max Weight (kg) | Reps Done | Date Set     |\n");
    printf("+--------------------------------+-----------------+-----------+--------------+\n");

    for (int k = 0; k < distinctCount; k++) {
        char dStr[16];
        formatDate(bestDates[k], dStr);
        printf("| %-30.30s | %-15.1f | %-9d | %-12s |\n",
               uniqueExercises[k], maxWeights[k], maxReps[k], dStr);
    }
    printf("+--------------------------------+-----------------+-----------+--------------+\n");
    printf("Total Exercises Mastered: %d\n", distinctCount);

    pauseScreen();
}

/* Delete an erroneous workout entry */
void deleteWorkoutLogUI(GymSystem *sys) {
    if (!sys || sys->workoutCount <= 0 || sys->workoutCount > MAX_WORKOUTS) {
        printf("[-] No valid workout records are available.\n");
        pauseScreen();
        return;
    }
    clearScreen();
    printf("==================================================\n");
    printf("               DELETE WORKOUT RECORD              \n");
    printf("==================================================\n");

    int logId = getIntInput("Enter Workout Log ID to remove: ", 1, 999999);
    int foundIdx = -1;
    for (int i = 0; i < sys->workoutCount; i++) {
        if (sys->workouts[i].workoutId == logId) {
            foundIdx = i;
            break;
        }
    }

    if (foundIdx == -1) {
        printf("\n[-] Workout Log ID %d not found.\n", logId);
        pauseScreen();
        return;
    }

    printf("\nRecord to delete:\n");
    printWorkoutRow(&sys->workouts[foundIdx]);

    printf("\nAre you sure you want to delete this workout log?\n 1. Yes\n 2. Cancel\n");
    int confirm = getIntInput("Choice (1-2): ", 1, 2);
    if (confirm == 1) {
        WorkoutLog removedEntry = sys->workouts[foundIdx];
        for (int i = foundIdx; i < sys->workoutCount - 1; i++) {
            sys->workouts[i] = sys->workouts[i + 1];
        }
        sys->workoutCount--;
        if (!saveWorkouts(sys)) {
            /* Restore the in-memory record if persistence failed. */
            for (int i = sys->workoutCount; i > foundIdx; i--) {
                sys->workouts[i] = sys->workouts[i - 1];
            }
            sys->workouts[foundIdx] = removedEntry;
            sys->workoutCount++;
            printf("\n[-] Could not save deletion. The workout record was restored.\n");
        } else {
            printf("\n[+] Workout record #%d deleted successfully.\n", logId);
        }
    } else {
        printf("\n[*] Operation cancelled.\n");
    }

    pauseScreen();
}

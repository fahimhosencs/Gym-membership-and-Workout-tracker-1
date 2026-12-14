#include "workout.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

int main(void) {
    GymSystem system;
    WorkoutAnalytics result;
    memset(&system, 0, sizeof(system));

    system.workoutCount = 4;
    system.workouts[0] = (WorkoutLog){
        .workoutId = 1, .memberId = 42, .sets = 3, .reps = 10,
        .weight = 50.0, .duration = 45, .date = {1, 6, 2026}
    };
    strcpy(system.workouts[0].exerciseName, "Bench Press");

    system.workouts[1] = (WorkoutLog){
        .workoutId = 2, .memberId = 42, .sets = 4, .reps = 8,
        .weight = 60.0, .duration = 30, .date = {1, 6, 2026}
    };
    strcpy(system.workouts[1].exerciseName, "Squat");

     
    system.workouts[2] = (WorkoutLog){
        .workoutId = 3, .memberId = 42, .sets = 5, .reps = 5,
        .weight = 100.0, .duration = 60, .date = {30, 6, 2026}
    };

     
    system.workouts[3] = (WorkoutLog){
        .workoutId = 4, .memberId = 99, .sets = 5, .reps = 5,
        .weight = 100.0, .duration = 60, .date = {15, 6, 2026}
    };

    assert(calculateMemberWorkoutAnalytics(
        &system, 42, (Date){1, 6, 2026}, (Date){30, 6, 2026}, &result));
    assert(result.sessions == 2);  
    assert(result.totalSets == 12);
    assert(result.totalReps == 87);
    assert(result.totalMinutes == 135);
    assert(fabs(result.totalVolumeKg - 5920.0) < 0.001);

     
    assert(calculateMemberWorkoutAnalytics(
        &system, 42, (Date){1, 6, 2026}, (Date){1, 6, 2026}, &result));
    assert(result.sessions == 1);
    assert(result.totalSets == 7);
    assert(result.totalReps == 62);
    assert(result.totalMinutes == 75);
    assert(fabs(result.totalVolumeKg - 3420.0) < 0.001);

     
    assert(calculateMemberWorkoutAnalytics(
        &system, 42, (Date){30, 6, 2026}, (Date){30, 6, 2026}, &result));
    assert(result.sessions == 1);
    assert(fabs(result.totalVolumeKg - 2500.0) < 0.001);

    assert(calculateMemberWorkoutAnalytics(
        &system, 42, (Date){1, 8, 2026}, (Date){31, 8, 2026}, &result));
    assert(result.sessions == 0);
    assert(result.totalVolumeKg == 0.0);

     
    assert(!calculateMemberWorkoutAnalytics(
        NULL, 42, (Date){1, 6, 2026}, (Date){30, 6, 2026}, &result));
    assert(!calculateMemberWorkoutAnalytics(
        &system, 0, (Date){1, 6, 2026}, (Date){30, 6, 2026}, &result));
    assert(!calculateMemberWorkoutAnalytics(
        &system, 42, (Date){31, 2, 2026}, (Date){30, 6, 2026}, &result));
    assert(!calculateMemberWorkoutAnalytics(
        &system, 42, (Date){30, 6, 2026}, (Date){1, 6, 2026}, &result));
     
    system.workoutCount = 1;
    system.workouts[0].weight = NAN;
    assert(calculateMemberWorkoutAnalytics(
        &system, 42, (Date){1, 6, 2026}, (Date){30, 6, 2026}, &result));
    assert(result.sessions == 0);
    system.workouts[0].weight = INFINITY;
    assert(calculateMemberWorkoutAnalytics(
        &system, 42, (Date){1, 6, 2026}, (Date){30, 6, 2026}, &result));
    assert(result.sessions == 0);

    /* Invalid workout records are ignored instead of affecting report totals. */
    system.workoutCount = 1;
    system.workouts[0] = (WorkoutLog){
        .workoutId = 10, .memberId = 42, .sets = 0, .reps = 10,
        .weight = 20.0, .duration = 30, .date = {10, 6, 2026}
    };
    assert(calculateMemberWorkoutAnalytics(
        &system, 42, (Date){1, 6, 2026}, (Date){30, 6, 2026}, &result));
    assert(result.sessions == 0 && result.totalSets == 0);

    system.workouts[0].sets = 3;
    system.workouts[0].reps = 501;
    assert(calculateMemberWorkoutAnalytics(
        &system, 42, (Date){1, 6, 2026}, (Date){30, 6, 2026}, &result));
    assert(result.sessions == 0);

    system.workouts[0].reps = 10;
    system.workouts[0].weight = -0.1;
    assert(calculateMemberWorkoutAnalytics(
        &system, 42, (Date){1, 6, 2026}, (Date){30, 6, 2026}, &result));
    assert(result.sessions == 0);

    system.workouts[0].weight = 1000.1;
    assert(calculateMemberWorkoutAnalytics(
        &system, 42, (Date){1, 6, 2026}, (Date){30, 6, 2026}, &result));
    assert(result.sessions == 0);

    system.workouts[0].weight = 20.0;
    system.workouts[0].duration = 0;
    assert(calculateMemberWorkoutAnalytics(
        &system, 42, (Date){1, 6, 2026}, (Date){30, 6, 2026}, &result));
    assert(result.sessions == 0);

    system.workouts[0].duration = 601;
    assert(calculateMemberWorkoutAnalytics(
        &system, 42, (Date){1, 6, 2026}, (Date){30, 6, 2026}, &result));
    assert(result.sessions == 0);

    system.workouts[0].duration = 30;
    system.workouts[0].date = (Date){31, 2, 2026};
    assert(calculateMemberWorkoutAnalytics(
        &system, 42, (Date){1, 6, 2026}, (Date){30, 6, 2026}, &result));
    assert(result.sessions == 0);

    system.workoutCount = MAX_WORKOUTS + 1;
    assert(!calculateMemberWorkoutAnalytics(
        &system, 42, (Date){1, 6, 2026}, (Date){30, 6, 2026}, &result));

    puts("PASS: date-range analytics, unique workout days, volume totals, member filtering, and invalid-record filtering");
    return 0;
}

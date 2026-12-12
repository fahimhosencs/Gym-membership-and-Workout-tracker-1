#ifndef WORKOUT_H
#define WORKOUT_H

#include "common.h"

/* Workout Tracker Prototypes */
void logWorkoutUI(GymSystem *sys, int memberId);
void viewWorkoutHistoryUI(const GymSystem *sys, int memberId);
void viewPersonalBestsUI(const GymSystem *sys, int memberId);
void deleteWorkoutLogUI(GymSystem *sys);

/* Core Lookup & Analysis Helpers */
int getMemberWorkoutCount(const GymSystem *sys, int memberId);
double getMemberTotalWorkoutMinutes(const GymSystem *sys, int memberId);
void printWorkoutRow(const WorkoutLog *w);

#endif /* WORKOUT_H */

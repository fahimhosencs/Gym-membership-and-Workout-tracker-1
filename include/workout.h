#ifndef WORKOUT_H
#define WORKOUT_H

#include "common.h"


void logWorkoutUI(GymSystem *sys, int memberId);
void viewWorkoutHistoryUI(const GymSystem *sys, int memberId);
void viewPersonalBestsUI(const GymSystem *sys, int memberId);
void deleteWorkoutLogUI(GymSystem *sys);


int getMemberWorkoutCount(const GymSystem *sys, int memberId);
double getMemberTotalWorkoutMinutes(const GymSystem *sys, int memberId);
void printWorkoutRow(const WorkoutLog *w);

#endif

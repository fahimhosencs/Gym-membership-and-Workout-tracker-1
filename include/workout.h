#ifndef WORKOUT_H
#define WORKOUT_H

#include "common.h"

 
typedef struct {
    int sessions;
    long long totalSets;
    long long totalReps;
    long long totalMinutes;
    double totalVolumeKg;
} WorkoutAnalytics;

 
void logWorkoutUI(GymSystem *sys, int memberId);
void viewWorkoutHistoryUI(const GymSystem *sys, int memberId);
void viewPersonalBestsUI(const GymSystem *sys, int memberId);
void deleteWorkoutLogUI(GymSystem *sys);

 
int getMemberWorkoutCount(const GymSystem *sys, int memberId);
double getMemberTotalWorkoutMinutes(const GymSystem *sys, int memberId);
bool calculateMemberWorkoutAnalytics(const GymSystem *sys, int memberId,
                                     Date startDate, Date endDate,
                                     WorkoutAnalytics *analytics);
void viewTrainingVolumeReportUI(const GymSystem *sys, int memberId);
void printWorkoutRow(const WorkoutLog *w);

#endif  

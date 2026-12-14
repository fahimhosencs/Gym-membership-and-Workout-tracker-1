#ifndef FILEIO_H
#define FILEIO_H

#include "common.h"

 
void initFileStorage(void);
bool loadAllData(GymSystem *sys);
bool saveAllData(const GymSystem *sys);
bool saveMembers(const GymSystem *sys);
bool loadMembers(GymSystem *sys);
bool saveWorkouts(const GymSystem *sys);
bool loadWorkouts(GymSystem *sys);
bool savePayments(const GymSystem *sys);
bool saveMemberAndPaymentsAtomically(const GymSystem *sys);
bool loadPayments(GymSystem *sys);
bool createDataBackup(void);
bool restoreDataBackup(GymSystem *sys);
bool exportAllDataToText(const GymSystem *sys);

#endif  

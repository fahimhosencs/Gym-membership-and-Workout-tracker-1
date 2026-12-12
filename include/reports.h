#ifndef REPORTS_H
#define REPORTS_H

#include "common.h"

/* Reports & Analytics Prototypes */
void viewOverallStatisticsUI(const GymSystem *sys);
void viewMemberProgressReportUI(const GymSystem *sys, int memberId);
void exportGymSummaryReportToFile(const GymSystem *sys);
void exportMemberReportToFile(const GymSystem *sys, int memberId);
void reportsMenuUI(const GymSystem *sys);

#endif /* REPORTS_H */

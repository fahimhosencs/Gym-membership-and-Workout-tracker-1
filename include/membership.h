#ifndef MEMBERSHIP_H
#define MEMBERSHIP_H

#include "common.h"

/* Membership Plan Details */
typedef struct {
    PlanType type;
    const char *name;
    int durationMonths;
    double fee;
} PlanInfo;

/* Plan helpers */
const PlanInfo* getPlanInfo(PlanType type);
const char* getPlanName(PlanType type);
double getPlanFee(PlanType type);
int getPlanDuration(PlanType type);
void displayAvailablePlans(void);

/* Expiry & Status */
typedef enum {
    STATUS_ACTIVE,
    STATUS_EXPIRING_SOON, /* Within 7 days */
    STATUS_EXPIRED
} MembershipStatus;

MembershipStatus getMembershipStatus(Date expiryDate);
const char* getStatusString(MembershipStatus status);
Date calculateExpiryDate(Date startDate, PlanType plan);

/* UI Actions */
void renewOrUpgradeMembershipUI(GymSystem *sys);
void viewMembershipsByStatusUI(const GymSystem *sys);
void recordPaymentUI(GymSystem *sys);
bool addPaymentRecord(GymSystem *sys, int memberId, double amount, Date date, PlanType plan, const char *note);

#endif /* MEMBERSHIP_H */

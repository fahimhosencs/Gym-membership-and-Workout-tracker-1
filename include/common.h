#ifndef COMMON_H
#define COMMON_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <time.h>

#define MAX_MEMBERS 500
#define MAX_WORKOUTS 2000
#define MAX_PAYMENTS 5000 /* In-memory ledger capacity; see payment history documentation. */
#define MAX_NAME_LEN 64
#define MAX_PHONE_LEN 20
#define MAX_ADDR_LEN 100
#define MAX_EXERCISE_LEN 50
#define ADMIN_PASS_FILE "data/admin_pass.dat"
#define MEMBERS_FILE "data/members.dat"
#define WORKOUTS_FILE "data/workouts.dat"
#define PAYMENTS_FILE "data/payments.dat"

/* Date Structure */
typedef struct {
    int day;
    int month;
    int year;
} Date;

/* Membership Plan Types */
typedef enum {
    PLAN_MONTHLY = 1,
    PLAN_QUARTERLY = 2,
    PLAN_HALF_YEARLY = 3,
    PLAN_YEARLY = 4
} PlanType;

/* Member Structure */
typedef struct {
    int id;
    char name[MAX_NAME_LEN];
    int age;
    char gender[12];
    char phone[MAX_PHONE_LEN];
    char address[MAX_ADDR_LEN];
    Date joinDate;
    PlanType plan;
    Date expiryDate;
    double lastPaymentAmount;
    Date lastPaymentDate;
    int isActive; /* 1 = active, 0 = deleted */
} Member;

/* Workout Record Structure */
typedef struct {
    int workoutId;
    int memberId;
    char exerciseName[MAX_EXERCISE_LEN];
    int sets;
    int reps;
    double weight;    /* weight in kg */
    int duration;     /* duration in minutes */
    Date date;
} WorkoutLog;

/* Payment transaction record; separate file keeps legacy Member layout compatible. */
typedef struct {
    int paymentId;
    int memberId;
    double amount;
    Date date;
    PlanType plan;
    char note[48];
} PaymentRecord;

/* System Context Structure */
typedef struct {
    Member members[MAX_MEMBERS];
    int memberCount;
    WorkoutLog workouts[MAX_WORKOUTS];
    int workoutCount;
    int nextMemberId;
    int nextWorkoutId;
    PaymentRecord payments[MAX_PAYMENTS];
    int paymentCount;
    int nextPaymentId;
} GymSystem;

#endif /* COMMON_H */

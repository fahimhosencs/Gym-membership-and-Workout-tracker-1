#include "fileio.h"
#include "utils.h"
#include <sys/stat.h>
#include <errno.h>
#include <math.h>
#include <stdint.h>

#define DATA_FILE_VERSION 1U
static const char DATA_FILE_MAGIC[8] = {'G','Y','M','D','A','T','A','1'};

static bool recoverPendingDatabaseTransaction(void);
static bool beginDatabaseTransaction(void);
static bool finishDatabaseTransaction(bool committed);
static bool copyBinaryFile(const char *srcPath, const char *dstPath);

typedef struct {
    char magic[8];
    uint32_t version;
    uint32_t recordSize;
    int32_t count;
    int32_t nextId;
} DataFileHeader;

static bool writeDataHeader(FILE *fp, size_t recordSize, int count, int nextId) {
    DataFileHeader header;
    memset(&header, 0, sizeof(header));
    memcpy(header.magic, DATA_FILE_MAGIC, sizeof(header.magic));
    header.version = DATA_FILE_VERSION;
    header.recordSize = (uint32_t)recordSize;
    header.count = (int32_t)count;
    header.nextId = (int32_t)nextId;
    return fwrite(&header, sizeof(header), 1, fp) == 1;
}

 
static bool readDataHeader(FILE *fp, size_t expectedRecordSize,
                           int maxCount, int *count, int *nextId) {
    DataFileHeader header;
    unsigned char prefix[8];
    size_t got = fread(prefix, 1, sizeof(prefix), fp);
    if (got != sizeof(prefix)) return false;

    if (memcmp(prefix, DATA_FILE_MAGIC, sizeof(prefix)) == 0) {
        memcpy(header.magic, prefix, sizeof(prefix));
        if (fread((unsigned char *)&header + sizeof(prefix), 1,
                  sizeof(header) - sizeof(prefix), fp) !=
            sizeof(header) - sizeof(prefix)) return false;
        if (header.version != DATA_FILE_VERSION ||
            header.recordSize != expectedRecordSize ||
            header.count < 0 || header.count > maxCount ||
            header.nextId <= 0) return false;
        *count = (int)header.count;
        *nextId = (int)header.nextId;
        return true;
    }

    if (fseek(fp, 0, SEEK_SET) != 0) return false;
    return fread(count, sizeof(int), 1, fp) == 1 &&
           fread(nextId, sizeof(int), 1, fp) == 1 &&
           *count >= 0 && *count <= maxCount && *nextId > 0;
}

#ifdef _WIN32
#include <windows.h>
#endif

#ifdef _WIN32
#include <direct.h>
#define CREATE_DIR(d) _mkdir(d)
#else
#include <sys/types.h>
#define CREATE_DIR(d) mkdir(d, 0755)
#endif


 
static bool replaceFileAtomically(const char *temporaryPath, const char *finalPath) {
#ifdef _WIN32
    return MoveFileExA(temporaryPath, finalPath,
                       MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
#else
    return rename(temporaryPath, finalPath) == 0;
#endif
}

 
void initFileStorage(void) {
    CREATE_DIR("data");
}



static const char *exportPlanName(PlanType plan) {
    switch (plan) {
        case PLAN_MONTHLY: return "Monthly";
        case PLAN_QUARTERLY: return "Quarterly";
        case PLAN_HALF_YEARLY: return "Half-Yearly";
        case PLAN_YEARLY: return "Yearly";
        default: return "Unknown";
    }
}
static void writeExportDate(FILE *fp, Date date) {
    fprintf(fp, "%02d-%02d-%04d", date.day, date.month, date.year);
}
bool exportAllDataToText(const GymSystem *sys) {
    if (!sys || sys->memberCount < 0 || sys->memberCount > MAX_MEMBERS ||
        sys->workoutCount < 0 || sys->workoutCount > MAX_WORKOUTS ||
        sys->paymentCount < 0 || sys->paymentCount > MAX_PAYMENTS) return false;
    initFileStorage();
    const char *tmp = "data/data.txt.tmp";
    FILE *fp = fopen(tmp, "w");
    if (!fp) return false;
    fprintf(fp, "COUNCIL OF KANGS - GYM DATABASE EXPORT\n========================================\n\n");
    fprintf(fp, "MEMBERS (%d)\n--------------\n", sys->memberCount);
    for (int i = 0; i < sys->memberCount; ++i) {
        const Member *m = &sys->members[i];
        fprintf(fp, "Member ID: %d\nName: %s\nAge: %d\nGender: %s\nPhone: %s\nAddress: %s\n",
                m->id, m->name, m->age, m->gender, m->phone, m->address);
        fprintf(fp, "Join Date: "); writeExportDate(fp, m->joinDate);
        fprintf(fp, "\nMembership: %s\nExpiry Date: ", exportPlanName(m->plan));
        writeExportDate(fp, m->expiryDate);
        fprintf(fp, "\nLast Payment: %.2f\nPayment Date: ", m->lastPaymentAmount);
        writeExportDate(fp, m->lastPaymentDate);
        fprintf(fp, "\nStatus: %s\n\n", m->isActive ? "Active" : "Inactive");
    }
    fprintf(fp, "\nWORKOUT RECORDS (%d)\n--------------------\n", sys->workoutCount);
    for (int i = 0; i < sys->workoutCount; ++i) {
        const WorkoutLog *w = &sys->workouts[i];
        fprintf(fp, "Workout ID: %d\nMember ID: %d\nExercise: %s\nSets: %d\nReps: %d\nWeight: %.2f kg\nDuration: %d minutes\nDate: ",
                w->workoutId, w->memberId, w->exerciseName, w->sets, w->reps, w->weight, w->duration);
        writeExportDate(fp, w->date); fprintf(fp, "\n\n");
    }
    fprintf(fp, "\nPAYMENT RECORDS (%d)\n---------------------\n", sys->paymentCount);
    for (int i = 0; i < sys->paymentCount; ++i) {
        const PaymentRecord *p = &sys->payments[i];
        fprintf(fp, "Payment ID: %d\nMember ID: %d\nAmount: %.2f\nPlan: %s\nDate: ",
                p->paymentId, p->memberId, p->amount, exportPlanName(p->plan));
        writeExportDate(fp, p->date); fprintf(fp, "\nNote: %s\n\n", p->note);
    }
    fprintf(fp, "END OF EXPORT\n");
    bool ok = fflush(fp) == 0;
    if (fclose(fp) != 0) ok = false;
    if (ok) ok = replaceFileAtomically(tmp, "data/data.txt");
    if (!ok) remove(tmp);
    return ok;
}

static bool validMemberRecord(const Member *member) {
    return member &&
           member->id > 0 &&
           memchr(member->name, '\0', sizeof(member->name)) != NULL &&
           memchr(member->gender, '\0', sizeof(member->gender)) != NULL &&
           memchr(member->phone, '\0', sizeof(member->phone)) != NULL &&
           memchr(member->address, '\0', sizeof(member->address)) != NULL &&
           member->age >= 12 && member->age <= 100 &&
           member->isActive >= 0 && member->isActive <= 1 &&
           member->plan >= PLAN_MONTHLY && member->plan <= PLAN_YEARLY &&
           isValidDate(member->joinDate) &&
           isValidDate(member->expiryDate) &&
           isfinite(member->lastPaymentAmount) &&
           member->lastPaymentAmount >= 0.0 &&
           isValidDate(member->lastPaymentDate);
}

static bool validWorkoutRecord(const WorkoutLog *workout) {
    return workout &&
           workout->workoutId > 0 &&
           workout->memberId > 0 &&
           memchr(workout->exerciseName, '\0', sizeof(workout->exerciseName)) != NULL &&
           workout->exerciseName[0] != '\0' &&
           workout->sets >= 1 && workout->sets <= 50 &&
           workout->reps >= 1 && workout->reps <= 500 &&
           isfinite(workout->weight) && workout->weight >= 0.0 &&
           workout->weight <= 1000.0 &&
           workout->duration >= 1 && workout->duration <= 600 &&
           isValidDate(workout->date);
}

static bool memberIdExists(const GymSystem *sys, int memberId) {
    if (!sys) return false;
    for (int i = 0; i < sys->memberCount; ++i) {
        if (sys->members[i].id == memberId) return true;
    }
    return false;
}

 
bool saveMembers(const GymSystem *sys) {
    if (!sys || sys->memberCount < 0 || sys->memberCount > MAX_MEMBERS ||
        sys->nextMemberId <= 0) {
        return false;
    }

    int maxMemberId = 0;
    for (int i = 0; i < sys->memberCount; ++i) {
        if (!validMemberRecord(&sys->members[i])) return false;
        if (sys->members[i].id > maxMemberId) maxMemberId = sys->members[i].id;
        for (int j = 0; j < i; ++j) {
            if (sys->members[j].id == sys->members[i].id) return false;
        }
    }
    if (sys->nextMemberId <= maxMemberId) return false;

    initFileStorage();
    char temporaryPath[sizeof(MEMBERS_FILE) + 8];
    snprintf(temporaryPath, sizeof(temporaryPath), "%s.tmp", MEMBERS_FILE);
    FILE *fp = fopen(temporaryPath, "wb");
    if (!fp) {
        printf("[-] Error opening %s for writing.\n", MEMBERS_FILE);
        return false;
    }

    bool ok = writeDataHeader(fp, sizeof(Member), sys->memberCount, sys->nextMemberId);

    if (ok && sys->memberCount > 0) {
        ok = fwrite(sys->members, sizeof(Member), (size_t)sys->memberCount, fp)
             == (size_t)sys->memberCount;
    }

    if (fflush(fp) != 0) ok = false;
    if (fclose(fp) != 0) ok = false;
    if (ok) ok = replaceFileAtomically(temporaryPath, MEMBERS_FILE);
    if (!ok) remove(temporaryPath);
    return ok;
}

 
bool loadMembers(GymSystem *sys) {
    if (!sys) return false;
    initFileStorage();

    FILE *fp = fopen(MEMBERS_FILE, "rb");
    if (!fp) {
        if (errno != ENOENT) return false;
        sys->memberCount = 0;
        sys->nextMemberId = 1001;
        return true;
    }

    int count = 0;
    int nextId = 1001;
    bool ok = readDataHeader(fp, sizeof(Member), MAX_MEMBERS, &count, &nextId);

    if (ok && count > 0) {
        ok = fread(sys->members, sizeof(Member), (size_t)count, fp)
             == (size_t)count;
    }

    if (ok) {
        int maxMemberId = 0;
        for (int i = 0; i < count; ++i) {
            if (!validMemberRecord(&sys->members[i])) { ok = false; break; }
            if (sys->members[i].id > maxMemberId) maxMemberId = sys->members[i].id;
            for (int j = 0; j < i; ++j) {
                if (sys->members[j].id == sys->members[i].id) { ok = false; break; }
            }
            if (!ok) break;
        }
        if (nextId <= maxMemberId) ok = false;
    }
    if (ferror(fp) || fgetc(fp) != EOF || ferror(fp)) {
        ok = false;
    }
    if (fclose(fp) != 0) {
        ok = false;
    }

    if (!ok) {
        sys->memberCount = 0;
        sys->nextMemberId = 1001;
        return false;
    }

    sys->memberCount = count;
    sys->nextMemberId = nextId;
    return true;
}

 
bool saveWorkouts(const GymSystem *sys) {
    if (!sys || sys->workoutCount < 0 || sys->workoutCount > MAX_WORKOUTS ||
        sys->nextWorkoutId <= 0) {
        return false;
    }

    int maxWorkoutId = 0;
    for (int i = 0; i < sys->workoutCount; ++i) {
        if (!validWorkoutRecord(&sys->workouts[i]) ||
            !memberIdExists(sys, sys->workouts[i].memberId)) return false;
        if (sys->workouts[i].workoutId > maxWorkoutId) maxWorkoutId = sys->workouts[i].workoutId;
        for (int j = 0; j < i; ++j) {
            if (sys->workouts[j].workoutId == sys->workouts[i].workoutId) return false;
        }
    }
    if (sys->nextWorkoutId <= maxWorkoutId) return false;

    initFileStorage();
    char temporaryPath[sizeof(WORKOUTS_FILE) + 8];
    snprintf(temporaryPath, sizeof(temporaryPath), "%s.tmp", WORKOUTS_FILE);
    FILE *fp = fopen(temporaryPath, "wb");
    if (!fp) {
        printf("[-] Error opening %s for writing.\n", WORKOUTS_FILE);
        return false;
    }

    bool ok = writeDataHeader(fp, sizeof(WorkoutLog), sys->workoutCount, sys->nextWorkoutId);

    if (ok && sys->workoutCount > 0) {
        ok = fwrite(sys->workouts, sizeof(WorkoutLog),
                    (size_t)sys->workoutCount, fp)
             == (size_t)sys->workoutCount;
    }

    if (fflush(fp) != 0) ok = false;
    if (fclose(fp) != 0) ok = false;
    if (ok) ok = replaceFileAtomically(temporaryPath, WORKOUTS_FILE);
    if (!ok) remove(temporaryPath);
    return ok;
}

 
bool loadWorkouts(GymSystem *sys) {
    if (!sys) return false;
    initFileStorage();

    FILE *fp = fopen(WORKOUTS_FILE, "rb");
    if (!fp) {
        if (errno != ENOENT) return false;
        sys->workoutCount = 0;
        sys->nextWorkoutId = 5001;
        return true;
    }

    int count = 0;
    int nextId = 5001;
    bool ok = readDataHeader(fp, sizeof(WorkoutLog), MAX_WORKOUTS, &count, &nextId);

    if (ok && count > 0) {
        ok = fread(sys->workouts, sizeof(WorkoutLog), (size_t)count, fp)
             == (size_t)count;
    }

    if (ok) {
        int maxWorkoutId = 0;
        for (int i = 0; i < count; ++i) {
            if (!validWorkoutRecord(&sys->workouts[i]) ||
                !memberIdExists(sys, sys->workouts[i].memberId)) { ok = false; break; }
            if (sys->workouts[i].workoutId > maxWorkoutId) maxWorkoutId = sys->workouts[i].workoutId;
            for (int j = 0; j < i; ++j) {
                if (sys->workouts[j].workoutId == sys->workouts[i].workoutId) { ok = false; break; }
            }
            if (!ok) break;
        }
        if (nextId <= maxWorkoutId) ok = false;
    }
    if (ferror(fp) || fgetc(fp) != EOF || ferror(fp)) {
        ok = false;
    }
    if (fclose(fp) != 0) {
        ok = false;
    }

    if (!ok) {
        sys->workoutCount = 0;
        sys->nextWorkoutId = 5001;
        return false;
    }

    sys->workoutCount = count;
    sys->nextWorkoutId = nextId;
    return true;
}



static bool validPaymentRecord(const PaymentRecord *payment) {
    return payment &&
           payment->paymentId > 0 &&
           payment->memberId > 0 &&
           isfinite(payment->amount) &&
           payment->amount >= 0.0 &&
           isValidDate(payment->date) &&
           payment->plan >= PLAN_MONTHLY &&
           payment->plan <= PLAN_YEARLY &&
           memchr(payment->note, '\0', sizeof(payment->note)) != NULL;
}

 
bool savePayments(const GymSystem *sys) {
    if (!sys || sys->paymentCount < 0 || sys->paymentCount > MAX_PAYMENTS ||
        sys->nextPaymentId <= 0) return false;
    int maxPaymentId = 0;
    for (int i = 0; i < sys->paymentCount; ++i) {
        if (!validPaymentRecord(&sys->payments[i]) ||
            !memberIdExists(sys, sys->payments[i].memberId)) return false;
        if (sys->payments[i].paymentId > maxPaymentId) maxPaymentId = sys->payments[i].paymentId;
        for (int j = 0; j < i; ++j) {
            if (sys->payments[j].paymentId == sys->payments[i].paymentId) return false;
        }
    }
    if (sys->nextPaymentId <= maxPaymentId) return false;

    initFileStorage();
    char temporaryPath[sizeof(PAYMENTS_FILE) + 8];
    snprintf(temporaryPath, sizeof(temporaryPath), "%s.tmp", PAYMENTS_FILE);
    FILE *fp = fopen(temporaryPath, "wb");
    if (!fp) return false;

    bool ok = writeDataHeader(fp, sizeof(PaymentRecord), sys->paymentCount, sys->nextPaymentId);
    if (ok && sys->paymentCount > 0) {
        ok = fwrite(sys->payments, sizeof(PaymentRecord),
                    (size_t)sys->paymentCount, fp) == (size_t)sys->paymentCount;
    }
    if (fflush(fp) != 0) ok = false;
    if (fclose(fp) != 0) ok = false;
    if (ok) ok = replaceFileAtomically(temporaryPath, PAYMENTS_FILE);
    if (!ok) remove(temporaryPath);
    return ok;
}

 
bool loadPayments(GymSystem *sys) {
    if (!sys) return false;
    initFileStorage();

    FILE *fp = fopen(PAYMENTS_FILE, "rb");
    if (!fp) {
        if (errno != ENOENT) return false;
        sys->paymentCount = 0;
        sys->nextPaymentId = 1;

        for (int i = 0; i < sys->memberCount && sys->paymentCount < MAX_PAYMENTS; ++i) {
            const Member *m = &sys->members[i];
            if (m->lastPaymentAmount <= 0.0 || !isfinite(m->lastPaymentAmount) ||
                !isValidDate(m->lastPaymentDate) ||
                m->plan < PLAN_MONTHLY || m->plan > PLAN_YEARLY) continue;
            PaymentRecord *p = &sys->payments[sys->paymentCount++];
            memset(p, 0, sizeof(*p));
            p->paymentId = sys->nextPaymentId++;
            p->memberId = m->id;
            p->amount = m->lastPaymentAmount;
            p->date = m->lastPaymentDate;
            p->plan = m->plan;
            strncpy(p->note, "Legacy latest payment", sizeof(p->note) - 1);
        }
        return savePayments(sys);
    }

    int count = 0;
    int nextId = 1;
    bool ok = readDataHeader(fp, sizeof(PaymentRecord), MAX_PAYMENTS, &count, &nextId);
    if (ok && count > 0) {
        ok = fread(sys->payments, sizeof(PaymentRecord), (size_t)count, fp)
             == (size_t)count;
    }
    if (ok) {
        int maxPaymentId = 0;
        for (int i = 0; i < count; ++i) {
            const PaymentRecord *p = &sys->payments[i];
            if (!validPaymentRecord(p) || !memberIdExists(sys, p->memberId)) {
                ok = false;
                break;
            }
            if (p->paymentId > maxPaymentId) maxPaymentId = p->paymentId;
            for (int j = 0; j < i; ++j) {
                if (sys->payments[j].paymentId == p->paymentId) {
                    ok = false;
                    break;
                }
            }
            if (!ok) break;
        }
        if (nextId <= maxPaymentId) ok = false;
    }
    if (ferror(fp) || fgetc(fp) != EOF || ferror(fp)) ok = false;
    if (fclose(fp) != 0) ok = false;

    if (!ok) {
        sys->paymentCount = 0;
        sys->nextPaymentId = 1;
        return false;
    }
    sys->paymentCount = count;
    sys->nextPaymentId = nextId;
    return true;
}

 
bool saveAllData(const GymSystem *sys) {
    if (!sys || !beginDatabaseTransaction()) return false;

    bool ok = saveMembers(sys) && saveWorkouts(sys) && savePayments(sys);
    if (!ok) {
        finishDatabaseTransaction(false);
        return false;
    }
    return finishDatabaseTransaction(true);
}

 
bool loadAllData(GymSystem *sys) {
    if (!sys || !recoverPendingDatabaseTransaction()) return false;

    bool okMembers = loadMembers(sys);
    bool okWorkouts = loadWorkouts(sys);
    bool okPayments = okMembers && okWorkouts ? loadPayments(sys) : false;
    if (!okMembers || !okWorkouts || !okPayments) {
         
        sys->memberCount = 0;
        sys->workoutCount = 0;
        sys->nextMemberId = 1001;
        sys->nextWorkoutId = 5001;
        sys->paymentCount = 0;
        sys->nextPaymentId = 1;
        return false;
    }
    return true;
}

 
static bool copyBinaryFile(const char *srcPath, const char *dstPath) {
    FILE *src = fopen(srcPath, "rb");
    if (!src) return false;

    char temporaryPath[512];
    snprintf(temporaryPath, sizeof(temporaryPath), "%s.tmp", dstPath);
    FILE *dst = fopen(temporaryPath, "wb");
    if (!dst) {
        fclose(src);
        return false;
    }

    char buffer[4096];
    size_t bytes;
    bool ok = true;

    while ((bytes = fread(buffer, 1, sizeof(buffer), src)) > 0) {
        if (fwrite(buffer, 1, bytes, dst) != bytes) {
            ok = false;
            break;
        }
    }

    if (ferror(src)) {
        ok = false;
    }
    if (fflush(dst) != 0) {
        ok = false;
    }
    if (fclose(src) != 0) {
        ok = false;
    }
    if (fclose(dst) != 0) {
        ok = false;
    }

    if (ok) ok = replaceFileAtomically(temporaryPath, dstPath);
    if (!ok) remove(temporaryPath);
    return ok;
}


 




typedef struct {
    char magic[8];
    uint32_t version;
    uint32_t hadMembers;
    uint32_t hadPayments;
    uint32_t hadWorkouts;
} DatabaseJournal;

static const char DATABASE_JOURNAL_MAGIC[8] = {'G','Y','M','T','X','N','1','\0'};
#define DATABASE_JOURNAL "data/database.txn"
#define DATABASE_MEMBERS_BACKUP "data/members.txn.bak"
#define DATABASE_PAYMENTS_BACKUP "data/payments.txn.bak"
#define DATABASE_WORKOUTS_BACKUP "data/workouts.txn.bak"

 
#define LEGACY_MEMBER_PAYMENT_JOURNAL "data/member_payment.txn"

static bool fileExistsForTransaction(const char *path, bool *exists) {
    FILE *fp = fopen(path, "rb");
    if (fp) {
        if (fclose(fp) != 0) return false;
        *exists = true;
        return true;
    }
    if (errno == ENOENT) {
        *exists = false;
        return true;
    }
    return false;
}

static bool restoreTransactionFile(const char *backupPath,
                                   const char *finalPath, bool existed) {
    if (existed) return copyBinaryFile(backupPath, finalPath);
    return remove(finalPath) == 0 || errno == ENOENT;
}

static bool recoverJournalAtPath(const char *journalPath, bool legacyPath) {
    FILE *journalFile = fopen(journalPath, "rb");
    if (!journalFile) return errno == ENOENT;

     
    struct {
        char magic[8];
        uint32_t version;
        uint32_t hadMembers;
        uint32_t hadPayments;
    } prefix;
    memset(&prefix, 0, sizeof(prefix));
    bool ok = fread(&prefix, sizeof(prefix), 1, journalFile) == 1;
    uint32_t hadWorkouts = 0;
    if (ok && prefix.version == 2) {
        ok = fread(&hadWorkouts, sizeof(hadWorkouts), 1, journalFile) == 1;
    }
    if (ok && (fgetc(journalFile) != EOF || ferror(journalFile))) ok = false;
    if (fclose(journalFile) != 0) ok = false;

    if (!ok || memcmp(prefix.magic, DATABASE_JOURNAL_MAGIC, 8) != 0 ||
        (prefix.version != 1 && prefix.version != 2) ||
        prefix.hadMembers > 1 || prefix.hadPayments > 1 ||
        hadWorkouts > 1 || (prefix.version == 1 && hadWorkouts != 0)) {
        return false;
    }

    ok = restoreTransactionFile(DATABASE_MEMBERS_BACKUP, MEMBERS_FILE,
                                prefix.hadMembers != 0);
    if (ok) {
        ok = restoreTransactionFile(DATABASE_PAYMENTS_BACKUP, PAYMENTS_FILE,
                                    prefix.hadPayments != 0);
    }
    if (ok && prefix.version == 2) {
        ok = restoreTransactionFile(DATABASE_WORKOUTS_BACKUP, WORKOUTS_FILE,
                                    hadWorkouts != 0);
    }
    if (!ok) return false;

    if (remove(journalPath) != 0) return false;
    remove(DATABASE_MEMBERS_BACKUP);
    remove(DATABASE_PAYMENTS_BACKUP);
    if (prefix.version == 2) remove(DATABASE_WORKOUTS_BACKUP);
    (void)legacyPath;
    return true;
}

static bool recoverPendingDatabaseTransaction(void) {
    if (!recoverJournalAtPath(DATABASE_JOURNAL, false)) return false;
    return recoverJournalAtPath(LEGACY_MEMBER_PAYMENT_JOURNAL, true);
}

static bool beginDatabaseTransaction(void) {
    bool journalExists = false;
    bool hadMembers = false, hadPayments = false, hadWorkouts = false;
     
    if (!fileExistsForTransaction(DATABASE_JOURNAL, &journalExists) || journalExists) {
        return false;
    }
    if (!fileExistsForTransaction(MEMBERS_FILE, &hadMembers) ||
        !fileExistsForTransaction(PAYMENTS_FILE, &hadPayments) ||
        !fileExistsForTransaction(WORKOUTS_FILE, &hadWorkouts)) return false;

    if (hadMembers) {
        if (!copyBinaryFile(MEMBERS_FILE, DATABASE_MEMBERS_BACKUP)) return false;
    } else {
        remove(DATABASE_MEMBERS_BACKUP);
    }
    if (hadPayments) {
        if (!copyBinaryFile(PAYMENTS_FILE, DATABASE_PAYMENTS_BACKUP)) return false;
    } else {
        remove(DATABASE_PAYMENTS_BACKUP);
    }
    if (hadWorkouts) {
        if (!copyBinaryFile(WORKOUTS_FILE, DATABASE_WORKOUTS_BACKUP)) return false;
    } else {
        remove(DATABASE_WORKOUTS_BACKUP);
    }

    DatabaseJournal journal;
    memset(&journal, 0, sizeof(journal));
    memcpy(journal.magic, DATABASE_JOURNAL_MAGIC, 8);
    journal.version = 2;
    journal.hadMembers = hadMembers ? 1U : 0U;
    journal.hadPayments = hadPayments ? 1U : 0U;
    journal.hadWorkouts = hadWorkouts ? 1U : 0U;

    char temporaryPath[sizeof(DATABASE_JOURNAL) + 8];
    snprintf(temporaryPath, sizeof(temporaryPath), "%s.tmp", DATABASE_JOURNAL);
    FILE *fp = fopen(temporaryPath, "wb");
    if (!fp) return false;
    bool ok = fwrite(&journal, sizeof(journal), 1, fp) == 1;
    if (fflush(fp) != 0) ok = false;
    if (fclose(fp) != 0) ok = false;
    if (ok) ok = replaceFileAtomically(temporaryPath, DATABASE_JOURNAL);
    if (!ok) remove(temporaryPath);
    return ok;
}

static bool finishDatabaseTransaction(bool committed) {
    const char *journalPath = DATABASE_JOURNAL;
    if (!committed) {
        if (!recoverJournalAtPath(journalPath, false)) return false;
        return true;
    }

    if (remove(journalPath) != 0) {
         
        return false;
    }
    remove(DATABASE_MEMBERS_BACKUP);
    remove(DATABASE_PAYMENTS_BACKUP);
    remove(DATABASE_WORKOUTS_BACKUP);
    return true;
}

bool saveMemberAndPaymentsAtomically(const GymSystem *sys) {
    if (!sys || !beginDatabaseTransaction()) return false;

    bool ok = saveMembers(sys) && savePayments(sys);
    if (!ok) {
        finishDatabaseTransaction(false);
        return false;
    }
    return finishDatabaseTransaction(true);
}

 
typedef struct {
    char magic[8];
    uint32_t version;
    uint64_t membersSize;
    uint64_t workoutsSize;
    uint64_t paymentsSize;
} BackupArchiveHeader;

static bool getBackupFileSize(const char *path, uint64_t *sizeOut) {
    FILE *fp = fopen(path, "rb");
    if (!fp) return false;
    bool ok = fseek(fp, 0, SEEK_END) == 0;
    long size = ok ? ftell(fp) : -1L;
    if (size < 0) ok = false;
    if (fclose(fp) != 0) ok = false;
    if (!ok) return false;
    *sizeOut = (uint64_t)size;
    return true;
}

static bool appendBackupFile(FILE *archive, const char *path, uint64_t expectedSize) {
    FILE *src = fopen(path, "rb");
    if (!src) return false;

    unsigned char buffer[8192];
    uint64_t copied = 0;
    bool ok = true;
    while (copied < expectedSize) {
        size_t wanted = expectedSize - copied > sizeof(buffer)
                      ? sizeof(buffer) : (size_t)(expectedSize - copied);
        size_t got = fread(buffer, 1, wanted, src);
        if (got == 0 || fwrite(buffer, 1, got, archive) != got) {
            ok = false;
            break;
        }
        copied += (uint64_t)got;
    }
    if (ferror(src) || copied != expectedSize) ok = false;
    if (fclose(src) != 0) ok = false;
    return ok;
}


 
static bool validateBackupMembers(const char *path, GymSystem *candidate) {
    FILE *fp = fopen(path, "rb");
    if (!fp) return false;
    int count = 0, nextId = 1001;
    bool ok = readDataHeader(fp, sizeof(Member), MAX_MEMBERS, &count, &nextId);
    if (ok && count > 0)
        ok = fread(candidate->members, sizeof(Member), (size_t)count, fp) == (size_t)count;
    int maxId = 0;
    for (int i = 0; ok && i < count; ++i) {
        if (!validMemberRecord(&candidate->members[i])) { ok = false; break; }
        if (candidate->members[i].id > maxId) maxId = candidate->members[i].id;
        for (int j = 0; j < i; ++j)
            if (candidate->members[j].id == candidate->members[i].id) { ok = false; break; }
    }
    if (nextId <= maxId) ok = false;
    if (ferror(fp) || fgetc(fp) != EOF || ferror(fp)) ok = false;
    if (fclose(fp) != 0) ok = false;
    if (ok) { candidate->memberCount = count; candidate->nextMemberId = nextId; }
    return ok;
}

static bool validateBackupWorkouts(const char *path, GymSystem *candidate) {
    FILE *fp = fopen(path, "rb");
    if (!fp) return false;
    int count = 0, nextId = 5001;
    bool ok = readDataHeader(fp, sizeof(WorkoutLog), MAX_WORKOUTS, &count, &nextId);
    if (ok && count > 0)
        ok = fread(candidate->workouts, sizeof(WorkoutLog), (size_t)count, fp) == (size_t)count;
    int maxId = 0;
    for (int i = 0; ok && i < count; ++i) {
        const WorkoutLog *w = &candidate->workouts[i];
        if (!validWorkoutRecord(w) || !memberIdExists(candidate, w->memberId)) { ok = false; break; }
        if (w->workoutId > maxId) maxId = w->workoutId;
        for (int j = 0; j < i; ++j)
            if (candidate->workouts[j].workoutId == w->workoutId) { ok = false; break; }
    }
    if (nextId <= maxId) ok = false;
    if (ferror(fp) || fgetc(fp) != EOF || ferror(fp)) ok = false;
    if (fclose(fp) != 0) ok = false;
    if (ok) { candidate->workoutCount = count; candidate->nextWorkoutId = nextId; }
    return ok;
}

static bool validateBackupPayments(const char *path, GymSystem *candidate) {
    FILE *fp = fopen(path, "rb");
    if (!fp) return false;
    int count = 0, nextId = 1;
    bool ok = readDataHeader(fp, sizeof(PaymentRecord), MAX_PAYMENTS, &count, &nextId);
    if (ok && count > 0)
        ok = fread(candidate->payments, sizeof(PaymentRecord), (size_t)count, fp) == (size_t)count;
    int maxId = 0;
    for (int i = 0; ok && i < count; ++i) {
        const PaymentRecord *p = &candidate->payments[i];
        if (!validPaymentRecord(p) || !memberIdExists(candidate, p->memberId)) { ok = false; break; }
        if (p->paymentId > maxId) maxId = p->paymentId;
        for (int j = 0; j < i; ++j)
            if (candidate->payments[j].paymentId == p->paymentId) { ok = false; break; }
    }
    if (nextId <= maxId) ok = false;
    if (ferror(fp) || fgetc(fp) != EOF || ferror(fp)) ok = false;
    if (fclose(fp) != 0) ok = false;
    if (ok) { candidate->paymentCount = count; candidate->nextPaymentId = nextId; }
    return ok;
}

static bool extractArchiveEntry(FILE *archive, uint64_t size, const char *path) {
    FILE *out = fopen(path, "wb");
    if (!out) return false;
    unsigned char buffer[8192];
    uint64_t copied = 0;
    bool ok = true;
    while (copied < size) {
        uint64_t remaining = size - copied;
        size_t wanted = remaining > sizeof(buffer) ? sizeof(buffer) : (size_t)remaining;
        size_t got = fread(buffer, 1, wanted, archive);
        if (got == 0 || fwrite(buffer, 1, got, out) != got) { ok = false; break; }
        copied += (uint64_t)got;
    }
    if (copied != size || ferror(archive)) ok = false;
    if (fflush(out) != 0) ok = false;
    if (fclose(out) != 0) ok = false;
    if (!ok) remove(path);
    return ok;
}

 



bool restoreDataBackup(GymSystem *sys) {
    if (!sys || !recoverPendingDatabaseTransaction()) return false;

    const char *archivePath = "data/database_backup.dat";
    const char *membersStage = "data/members.restore.tmp";
    const char *workoutsStage = "data/workouts.restore.tmp";
    const char *paymentsStage = "data/payments.restore.tmp";
    FILE *archive = fopen(archivePath, "rb");
    if (!archive) return false;

    BackupArchiveHeader header;
    bool ok = fread(&header, sizeof(header), 1, archive) == 1 &&
              memcmp(header.magic, "GYMBKUP1", 8) == 0 && header.version == 1;
    uint64_t archiveSize = 0;
    if (ok) ok = getBackupFileSize(archivePath, &archiveSize);
    const uint64_t maxMembers = sizeof(DataFileHeader) + (uint64_t)MAX_MEMBERS * sizeof(Member);
    const uint64_t maxWorkouts = sizeof(DataFileHeader) + (uint64_t)MAX_WORKOUTS * sizeof(WorkoutLog);
    const uint64_t maxPayments = sizeof(DataFileHeader) + (uint64_t)MAX_PAYMENTS * sizeof(PaymentRecord);
    if (ok && (header.membersSize < 2U * sizeof(int) || header.membersSize > maxMembers ||
               header.workoutsSize < 2U * sizeof(int) || header.workoutsSize > maxWorkouts ||
               header.paymentsSize < 2U * sizeof(int) || header.paymentsSize > maxPayments))
        ok = false;
    if (ok && (header.membersSize > UINT64_MAX - header.workoutsSize ||
               header.membersSize + header.workoutsSize > UINT64_MAX - header.paymentsSize))
        ok = false;
    if (ok && sizeof(header) + header.membersSize + header.workoutsSize +
              header.paymentsSize != archiveSize) ok = false;

    remove(membersStage); remove(workoutsStage); remove(paymentsStage);
    if (ok) ok = extractArchiveEntry(archive, header.membersSize, membersStage);
    if (ok) ok = extractArchiveEntry(archive, header.workoutsSize, workoutsStage);
    if (ok) ok = extractArchiveEntry(archive, header.paymentsSize, paymentsStage);
    if (fclose(archive) != 0) ok = false;

    static GymSystem candidate;
    if (ok) {
        memset(&candidate, 0, sizeof(candidate));
        ok = validateBackupMembers(membersStage, &candidate) &&
             validateBackupWorkouts(workoutsStage, &candidate) &&
             validateBackupPayments(paymentsStage, &candidate);
    }
    if (!ok) {
        remove(membersStage); remove(workoutsStage); remove(paymentsStage);
        printf("[-] Restore rejected: archive is truncated, malformed, or contains invalid database records.\n");
        return false;
    }

    if (!beginDatabaseTransaction()) {
        remove(membersStage); remove(workoutsStage); remove(paymentsStage);
        return false;
    }
    ok = replaceFileAtomically(membersStage, MEMBERS_FILE) &&
         replaceFileAtomically(workoutsStage, WORKOUTS_FILE) &&
         replaceFileAtomically(paymentsStage, PAYMENTS_FILE);
    if (!ok) {
        bool rolledBack = finishDatabaseTransaction(false);
        remove(membersStage); remove(workoutsStage); remove(paymentsStage);
        if (!rolledBack)
            printf("[-] Restore failed and automatic rollback needs recovery at next startup. Do not delete the data folder.\n");
        return false;
    }
    if (!finishDatabaseTransaction(true)) {
         
        return false;
    }

    *sys = candidate;
    printf("[+] Database restored successfully from '%s'.\n", archivePath);
    return true;
}

 
bool createDataBackup(void) {
    if (!recoverPendingDatabaseTransaction()) {
        printf("[-] Backup cancelled: pending database recovery could not be completed.\n");
        return false;
    }

    BackupArchiveHeader header;
    memset(&header, 0, sizeof(header));
    memcpy(header.magic, "GYMBKUP1", 8);
    header.version = 1;

    if (!getBackupFileSize(MEMBERS_FILE, &header.membersSize) ||
        !getBackupFileSize(WORKOUTS_FILE, &header.workoutsSize) ||
        !getBackupFileSize(PAYMENTS_FILE, &header.paymentsSize)) {
        printf("[-] Backup cancelled: one or more database files are unavailable.\n");
        return false;
    }

    const char *backupPath = "data/database_backup.dat";
    const char *temporaryPath = "data/database_backup.dat.tmp";
    FILE *archive = fopen(temporaryPath, "wb");
    if (!archive) return false;

    bool ok = fwrite(&header, sizeof(header), 1, archive) == 1;
    if (ok) ok = appendBackupFile(archive, MEMBERS_FILE, header.membersSize);
    if (ok) ok = appendBackupFile(archive, WORKOUTS_FILE, header.workoutsSize);
    if (ok) ok = appendBackupFile(archive, PAYMENTS_FILE, header.paymentsSize);
    if (fflush(archive) != 0) ok = false;
    if (fclose(archive) != 0) ok = false;

    if (ok) ok = replaceFileAtomically(temporaryPath, backupPath);
    if (!ok) {
        remove(temporaryPath);
        printf("[-] Backup failed. The previous complete backup was preserved.\n");
        return false;
    }

    printf("[+] Complete atomic database backup created: '%s'.\n", backupPath);
    return true;
}

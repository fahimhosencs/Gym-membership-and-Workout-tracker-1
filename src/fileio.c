#include "fileio.h"
#include "utils.h"
#include <sys/stat.h>
#include <errno.h>
#include <math.h>
#include <stdint.h>

#define DATA_FILE_VERSION 1U
static const char DATA_FILE_MAGIC[8] = {'G','Y','M','D','A','T','A','1'};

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

/* Accept the previous count/nextId header for backward-compatible migration. */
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


/* Replace a data file only after the complete temporary file has been flushed. */
static bool replaceFileAtomically(const char *temporaryPath, const char *finalPath) {
#ifdef _WIN32
    return MoveFileExA(temporaryPath, finalPath,
                       MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
#else
    return rename(temporaryPath, finalPath) == 0;
#endif
}

/* Initialize directory */
void initFileStorage(void) {
    CREATE_DIR("data");
}

/* Save members to binary file */
bool saveMembers(const GymSystem *sys) {
    if (!sys || sys->memberCount < 0 || sys->memberCount > MAX_MEMBERS ||
        sys->nextMemberId <= 0) {
        return false;
    }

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

/* Load members from binary file */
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

/* Save workouts to binary file */
bool saveWorkouts(const GymSystem *sys) {
    if (!sys || sys->workoutCount < 0 || sys->workoutCount > MAX_WORKOUTS ||
        sys->nextWorkoutId <= 0) {
        return false;
    }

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

/* Load workouts from binary file */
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

/* Save payment transactions independently of member profile records. */
bool savePayments(const GymSystem *sys) {
    if (!sys || sys->paymentCount < 0 || sys->paymentCount > MAX_PAYMENTS ||
        sys->nextPaymentId <= 0) return false;
    for (int i = 0; i < sys->paymentCount; ++i) {
        if (!validPaymentRecord(&sys->payments[i])) return false;
    }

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

/* Load the ledger. Legacy databases are seeded with each member's latest known payment. */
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
            if (!validPaymentRecord(p)) {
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

/* Save all persistent records. */
bool saveAllData(const GymSystem *sys) {
    bool okMembers = saveMembers(sys);
    bool okWorkouts = saveWorkouts(sys);
    bool okPayments = savePayments(sys);
    return okMembers && okWorkouts && okPayments;
}

/* Load members, workouts, and payment history */
bool loadAllData(GymSystem *sys) {
    if (!sys) return false;

    bool okMembers = loadMembers(sys);
    bool okWorkouts = loadWorkouts(sys);
    bool okPayments = okMembers && okWorkouts ? loadPayments(sys) : false;
    if (!okMembers || !okWorkouts || !okPayments) {
        /* Never continue with a partially loaded database. */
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

/* File copy helper for backups */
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

/* Create backup of existing data files */
bool createDataBackup(void) {
    bool membersOk = copyBinaryFile(MEMBERS_FILE, "data/members_backup.dat");
    bool workoutsOk = copyBinaryFile(WORKOUTS_FILE, "data/workouts_backup.dat");
    bool paymentsOk = copyBinaryFile(PAYMENTS_FILE, "data/payments_backup.dat");

    if (membersOk && workoutsOk && paymentsOk) {
        printf("[+] Complete database backup created in 'data/' (members, workouts, payments).\n");
        return true;
    }
    if (membersOk || workoutsOk || paymentsOk) {
        printf("[!] Partial backup created. Check all three backup files.\n");
        return false;
    }

    printf("[-] No complete data backup could be created.\n");
    return false;
}

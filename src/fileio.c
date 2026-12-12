#include "fileio.h"
#include <sys/stat.h>

#ifdef _WIN32
#include <direct.h>
#define CREATE_DIR(d) _mkdir(d)
#else
#include <sys/types.h>
#define CREATE_DIR(d) mkdir(d, 0755)
#endif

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
    FILE *fp = fopen(MEMBERS_FILE, "wb");
    if (!fp) {
        printf("[-] Error opening %s for writing.\n", MEMBERS_FILE);
        return false;
    }

    bool ok = fwrite(&sys->memberCount, sizeof(int), 1, fp) == 1 &&
              fwrite(&sys->nextMemberId, sizeof(int), 1, fp) == 1;

    if (ok && sys->memberCount > 0) {
        ok = fwrite(sys->members, sizeof(Member), (size_t)sys->memberCount, fp)
             == (size_t)sys->memberCount;
    }

    if (fclose(fp) != 0) {
        ok = false;
    }
    return ok;
}

/* Load members from binary file */
bool loadMembers(GymSystem *sys) {
    if (!sys) return false;
    initFileStorage();

    FILE *fp = fopen(MEMBERS_FILE, "rb");
    if (!fp) {
        sys->memberCount = 0;
        sys->nextMemberId = 1001;
        return true;
    }

    int count = 0;
    int nextId = 1001;
    bool ok = fread(&count, sizeof(int), 1, fp) == 1 &&
              fread(&nextId, sizeof(int), 1, fp) == 1 &&
              count >= 0 && count <= MAX_MEMBERS &&
              nextId > 0;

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
    FILE *fp = fopen(WORKOUTS_FILE, "wb");
    if (!fp) {
        printf("[-] Error opening %s for writing.\n", WORKOUTS_FILE);
        return false;
    }

    bool ok = fwrite(&sys->workoutCount, sizeof(int), 1, fp) == 1 &&
              fwrite(&sys->nextWorkoutId, sizeof(int), 1, fp) == 1;

    if (ok && sys->workoutCount > 0) {
        ok = fwrite(sys->workouts, sizeof(WorkoutLog),
                    (size_t)sys->workoutCount, fp)
             == (size_t)sys->workoutCount;
    }

    if (fclose(fp) != 0) {
        ok = false;
    }
    return ok;
}

/* Load workouts from binary file */
bool loadWorkouts(GymSystem *sys) {
    if (!sys) return false;
    initFileStorage();

    FILE *fp = fopen(WORKOUTS_FILE, "rb");
    if (!fp) {
        sys->workoutCount = 0;
        sys->nextWorkoutId = 5001;
        return true;
    }

    int count = 0;
    int nextId = 5001;
    bool ok = fread(&count, sizeof(int), 1, fp) == 1 &&
              fread(&nextId, sizeof(int), 1, fp) == 1 &&
              count >= 0 && count <= MAX_WORKOUTS &&
              nextId > 0;

    if (ok && count > 0) {
        ok = fread(sys->workouts, sizeof(WorkoutLog), (size_t)count, fp)
             == (size_t)count;
    }

    if (ferror(fp) || fgetc(fp) != EOF) {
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

/* Save both members and workouts */
bool saveAllData(const GymSystem *sys) {
    bool ok1 = saveMembers(sys);
    bool ok2 = saveWorkouts(sys);
    return ok1 && ok2;
}

/* Load both members and workouts */
bool loadAllData(GymSystem *sys) {
    if (!sys) return false;

    bool okMembers = loadMembers(sys);
    bool okWorkouts = loadWorkouts(sys);
    if (!okMembers || !okWorkouts) {
        /* Never continue with a partially loaded database. */
        sys->memberCount = 0;
        sys->workoutCount = 0;
        sys->nextMemberId = 1001;
        sys->nextWorkoutId = 5001;
        return false;
    }
    return true;
}

/* File copy helper for backups */
static bool copyBinaryFile(const char *srcPath, const char *dstPath) {
    FILE *src = fopen(srcPath, "rb");
    if (!src) return false;

    FILE *dst = fopen(dstPath, "wb");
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

    if (!ok) {
        remove(dstPath);
    }
    return ok;
}

/* Create backup of existing data files */
bool createDataBackup(void) {
    bool b1 = copyBinaryFile(MEMBERS_FILE, "data/members_backup.dat");
    bool b2 = copyBinaryFile(WORKOUTS_FILE, "data/workouts_backup.dat");

    if (b1 && b2) {
        printf("[+] Data backup created successfully in 'data/' folder.\n");
        return true;
    }
    if (b1 || b2) {
        printf("[!] Partial backup created. Check that both data files exist.\n");
        return false;
    }

    printf("[-] No complete data backup could be created.\n");
    return false;
}

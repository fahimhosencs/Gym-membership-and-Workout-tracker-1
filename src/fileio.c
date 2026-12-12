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
    if (!sys) return false;
    initFileStorage();

    FILE *fp = fopen(MEMBERS_FILE, "wb");
    if (!fp) {
        printf("[-] Error opening %s for writing.\n", MEMBERS_FILE);
        return false;
    }

    /* Write count and nextMemberId first */
    if (fwrite(&sys->memberCount, sizeof(int), 1, fp) != 1 ||
        fwrite(&sys->nextMemberId, sizeof(int), 1, fp) != 1) {
        fclose(fp);
        return false;
    }

    /* Write member records */
    if (sys->memberCount > 0) {
        size_t written = fwrite(sys->members, sizeof(Member), (size_t)sys->memberCount, fp);
        if (written != (size_t)sys->memberCount) {
            fclose(fp);
            return false;
        }
    }

    fclose(fp);
    return true;
}

/* Load members from binary file */
bool loadMembers(GymSystem *sys) {
    if (!sys) return false;
    initFileStorage();

    FILE *fp = fopen(MEMBERS_FILE, "rb");
    if (!fp) {
        /* File doesn't exist yet, start empty */
        sys->memberCount = 0;
        sys->nextMemberId = 1001;
        return true;
    }

    if (fread(&sys->memberCount, sizeof(int), 1, fp) != 1 ||
        fread(&sys->nextMemberId, sizeof(int), 1, fp) != 1) {
        sys->memberCount = 0;
        sys->nextMemberId = 1001;
        fclose(fp);
        return false;
    }

    if (sys->memberCount > MAX_MEMBERS) {
        sys->memberCount = MAX_MEMBERS;
    }

    if (sys->memberCount > 0) {
        fread(sys->members, sizeof(Member), (size_t)sys->memberCount, fp);
    }

    fclose(fp);
    return true;
}

/* Save workouts to binary file */
bool saveWorkouts(const GymSystem *sys) {
    if (!sys) return false;
    initFileStorage();

    FILE *fp = fopen(WORKOUTS_FILE, "wb");
    if (!fp) {
        printf("[-] Error opening %s for writing.\n", WORKOUTS_FILE);
        return false;
    }

    if (fwrite(&sys->workoutCount, sizeof(int), 1, fp) != 1 ||
        fwrite(&sys->nextWorkoutId, sizeof(int), 1, fp) != 1) {
        fclose(fp);
        return false;
    }

    if (sys->workoutCount > 0) {
        size_t written = fwrite(sys->workouts, sizeof(WorkoutLog), (size_t)sys->workoutCount, fp);
        if (written != (size_t)sys->workoutCount) {
            fclose(fp);
            return false;
        }
    }

    fclose(fp);
    return true;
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

    if (fread(&sys->workoutCount, sizeof(int), 1, fp) != 1 ||
        fread(&sys->nextWorkoutId, sizeof(int), 1, fp) != 1) {
        sys->workoutCount = 0;
        sys->nextWorkoutId = 5001;
        fclose(fp);
        return false;
    }

    if (sys->workoutCount > MAX_WORKOUTS) {
        sys->workoutCount = MAX_WORKOUTS;
    }

    if (sys->workoutCount > 0) {
        fread(sys->workouts, sizeof(WorkoutLog), (size_t)sys->workoutCount, fp);
    }

    fclose(fp);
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
    bool ok1 = loadMembers(sys);
    bool ok2 = loadWorkouts(sys);
    return ok1 && ok2;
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
    while ((bytes = fread(buffer, 1, sizeof(buffer), src)) > 0) {
        fwrite(buffer, 1, bytes, dst);
    }

    fclose(src);
    fclose(dst);
    return true;
}

/* Create backup of existing data files */
bool createDataBackup(void) {
    bool b1 = copyBinaryFile(MEMBERS_FILE, "data/members_backup.dat");
    bool b2 = copyBinaryFile(WORKOUTS_FILE, "data/workouts_backup.dat");
    if (b1 || b2) {
        printf("[+] Data backup created successfully in 'data/' folder.\n");
        return true;
    }
    printf("[-] No existing data to back up.\n");
    return false;
}

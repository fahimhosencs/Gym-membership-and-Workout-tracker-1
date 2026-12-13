#include "fileio.h"
#include <sys/stat.h>
#include <errno.h>

#ifdef _WIN32
#include <direct.h>
#include <windows.h>
#define CREATE_DIR(d) _mkdir(d)
#else
#include <sys/types.h>
#define CREATE_DIR(d) mkdir(d, 0755)
#endif

#define MEMBERS_TEMP_FILE "data/members.dat.tmp"
#define WORKOUTS_TEMP_FILE "data/workouts.dat.tmp"
#define MEMBERS_BACKUP_TEMP "data/members_backup.dat.tmp"
#define WORKOUTS_BACKUP_TEMP "data/workouts_backup.dat.tmp"

static bool publishTempFile(const char *tempPath, const char *targetPath) {
#ifdef _WIN32
    return MoveFileExA(tempPath, targetPath,
                       MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
#else
    return rename(tempPath, targetPath) == 0;
#endif
}

static bool finishWrite(FILE *fp) {
    bool ok = (fflush(fp) == 0);
    if (fclose(fp) != 0) ok = false;
    return ok;
}

void initFileStorage(void) {
    CREATE_DIR("data");
}

bool saveMembers(const GymSystem *sys) {
    if (!sys || sys->memberCount < 0 || sys->memberCount > MAX_MEMBERS ||
        sys->nextMemberId <= 0) return false;

    initFileStorage();
    FILE *fp = fopen(MEMBERS_TEMP_FILE, "wb");
    if (!fp) {
        printf("[-] Error opening temporary member file for writing.\n");
        return false;
    }

    bool ok = fwrite(&sys->memberCount, sizeof(int), 1, fp) == 1 &&
              fwrite(&sys->nextMemberId, sizeof(int), 1, fp) == 1;
    if (ok && sys->memberCount > 0) {
        ok = fwrite(sys->members, sizeof(Member),
                    (size_t)sys->memberCount, fp) == (size_t)sys->memberCount;
    }
    if (!finishWrite(fp)) ok = false;

    if (!ok || !publishTempFile(MEMBERS_TEMP_FILE, MEMBERS_FILE)) {
        remove(MEMBERS_TEMP_FILE);
        printf("[-] Member data could not be saved safely.\n");
        return false;
    }
    return true;
}

bool loadMembers(GymSystem *sys) {
    if (!sys) return false;
    initFileStorage();

    FILE *fp = fopen(MEMBERS_FILE, "rb");
    if (!fp) {
        if (errno == ENOENT) {
            sys->memberCount = 0;
            sys->nextMemberId = 1001;
            return true;
        }
        return false;
    }

    int count = 0;
    int nextId = 0;
    bool ok = fread(&count, sizeof(int), 1, fp) == 1 &&
              fread(&nextId, sizeof(int), 1, fp) == 1 &&
              count >= 0 && count <= MAX_MEMBERS && nextId > 0;

    if (ok && count > 0) {
        ok = fread(sys->members, sizeof(Member), (size_t)count, fp) == (size_t)count;
    }
    if (ok && fgetc(fp) != EOF) ok = false;
    if (ferror(fp)) ok = false;
    if (fclose(fp) != 0) ok = false;

    if (!ok) {
        printf("[-] Member database is incomplete or invalid; it was not loaded.\n");
        return false;
    }

    sys->memberCount = count;
    sys->nextMemberId = nextId;
    return true;
}

bool saveWorkouts(const GymSystem *sys) {
    if (!sys || sys->workoutCount < 0 || sys->workoutCount > MAX_WORKOUTS ||
        sys->nextWorkoutId <= 0) return false;

    initFileStorage();
    FILE *fp = fopen(WORKOUTS_TEMP_FILE, "wb");
    if (!fp) {
        printf("[-] Error opening temporary workout file for writing.\n");
        return false;
    }

    bool ok = fwrite(&sys->workoutCount, sizeof(int), 1, fp) == 1 &&
              fwrite(&sys->nextWorkoutId, sizeof(int), 1, fp) == 1;
    if (ok && sys->workoutCount > 0) {
        ok = fwrite(sys->workouts, sizeof(WorkoutLog),
                    (size_t)sys->workoutCount, fp) == (size_t)sys->workoutCount;
    }
    if (!finishWrite(fp)) ok = false;

    if (!ok || !publishTempFile(WORKOUTS_TEMP_FILE, WORKOUTS_FILE)) {
        remove(WORKOUTS_TEMP_FILE);
        printf("[-] Workout data could not be saved safely.\n");
        return false;
    }
    return true;
}

bool loadWorkouts(GymSystem *sys) {
    if (!sys) return false;
    initFileStorage();

    FILE *fp = fopen(WORKOUTS_FILE, "rb");
    if (!fp) {
        if (errno == ENOENT) {
            sys->workoutCount = 0;
            sys->nextWorkoutId = 5001;
            return true;
        }
        return false;
    }

    int count = 0;
    int nextId = 0;
    bool ok = fread(&count, sizeof(int), 1, fp) == 1 &&
              fread(&nextId, sizeof(int), 1, fp) == 1 &&
              count >= 0 && count <= MAX_WORKOUTS && nextId > 0;

    if (ok && count > 0) {
        ok = fread(sys->workouts, sizeof(WorkoutLog),
                   (size_t)count, fp) == (size_t)count;
    }
    if (ok && fgetc(fp) != EOF) ok = false;
    if (ferror(fp)) ok = false;
    if (fclose(fp) != 0) ok = false;

    if (!ok) {
        printf("[-] Workout database is incomplete or invalid; it was not loaded.\n");
        return false;
    }

    sys->workoutCount = count;
    sys->nextWorkoutId = nextId;
    return true;
}

bool saveAllData(const GymSystem *sys) {
    bool ok1 = saveMembers(sys);
    bool ok2 = saveWorkouts(sys);
    return ok1 && ok2;
}

bool loadAllData(GymSystem *sys) {
    bool ok1 = loadMembers(sys);
    bool ok2 = loadWorkouts(sys);
    return ok1 && ok2;
}

static bool copyBinaryFile(const char *srcPath, const char *dstPath,
                           const char *tempPath) {
    FILE *src = fopen(srcPath, "rb");
    if (!src) return false;

    FILE *dst = fopen(tempPath, "wb");
    if (!dst) {
        fclose(src);
        return false;
    }

    bool ok = true;
    char buffer[4096];
    size_t bytes;
    while ((bytes = fread(buffer, 1, sizeof(buffer), src)) > 0) {
        if (fwrite(buffer, 1, bytes, dst) != bytes) {
            ok = false;
            break;
        }
    }
    if (ferror(src)) ok = false;
    if (fclose(src) != 0) ok = false;
    if (!finishWrite(dst)) ok = false;

    if (!ok || !publishTempFile(tempPath, dstPath)) {
        remove(tempPath);
        return false;
    }
    return true;
}

bool createDataBackup(void) {
    initFileStorage();
    bool membersOk = copyBinaryFile(MEMBERS_FILE, "data/members_backup.dat",
                                    MEMBERS_BACKUP_TEMP);
    bool workoutsOk = copyBinaryFile(WORKOUTS_FILE, "data/workouts_backup.dat",
                                     WORKOUTS_BACKUP_TEMP);

    if (membersOk && workoutsOk) {
        printf("[+] Both member and workout backups were created successfully.\n");
        return true;
    }

    printf("[-] Backup incomplete. Both database files must be copied successfully.\n");
    return false;
}

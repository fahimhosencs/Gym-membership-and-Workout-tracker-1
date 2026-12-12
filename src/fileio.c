#include "fileio.h"
#include <errno.h>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <direct.h>
#define CREATE_DIR(d) _mkdir(d)
#else
#include <sys/types.h>
#include <sys/stat.h>
#define CREATE_DIR(d) mkdir(d, 0755)
#endif

/* Create the data directory if it does not already exist. */
void initFileStorage(void) {
    if (CREATE_DIR("data") != 0 && errno != EEXIST) {
        printf("[-] Could not create data directory.\n");
    }
}

/*
 * Replace a data file only after its temporary copy has been written
 * successfully. The temporary file is kept in the same directory so
 * the final rename stays on the same filesystem.
 */
static bool replaceDataFile(const char *temporaryPath, const char *targetPath) {
#ifdef _WIN32
    return MoveFileExA(temporaryPath, targetPath,
                       MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
#else
    return rename(temporaryPath, targetPath) == 0;
#endif
}

/* Write one complete binary file through a temporary file. */
static bool finishTemporaryFile(FILE *fp, const char *temporaryPath,
                                const char *targetPath, bool writeOk) {
    bool closeOk = (fclose(fp) == 0);

    if (!writeOk || !closeOk) {
        remove(temporaryPath);
        return false;
    }

    if (!replaceDataFile(temporaryPath, targetPath)) {
        printf("[-] Could not safely replace %s.\n", targetPath);
        remove(temporaryPath);
        return false;
    }

    return true;
}

/* Save members to binary file without truncating the existing file first. */
bool saveMembers(const GymSystem *sys) {
    char temporaryPath[sizeof(MEMBERS_FILE) + 5];
    FILE *fp;
    bool writeOk = true;

    if (!sys || sys->memberCount < 0 || sys->memberCount > MAX_MEMBERS) {
        return false;
    }

    initFileStorage();
    snprintf(temporaryPath, sizeof(temporaryPath), "%s.tmp", MEMBERS_FILE);

    fp = fopen(temporaryPath, "wb");
    if (!fp) {
        printf("[-] Error opening temporary member file for writing.\n");
        return false;
    }

    if (fwrite(&sys->memberCount, sizeof(sys->memberCount), 1, fp) != 1 ||
        fwrite(&sys->nextMemberId, sizeof(sys->nextMemberId), 1, fp) != 1) {
        writeOk = false;
    }

    if (writeOk && sys->memberCount > 0 &&
        fwrite(sys->members, sizeof(Member), (size_t)sys->memberCount, fp)
            != (size_t)sys->memberCount) {
        writeOk = false;
    }

    return finishTemporaryFile(fp, temporaryPath, MEMBERS_FILE, writeOk);
}

/* Load members only after validating the complete record section. */
bool loadMembers(GymSystem *sys) {
    FILE *fp;
    int count;
    int nextId;
    Member loadedMembers[MAX_MEMBERS];

    if (!sys) return false;
    initFileStorage();

    fp = fopen(MEMBERS_FILE, "rb");
    if (!fp) {
        if (errno == ENOENT) {
            sys->memberCount = 0;
            sys->nextMemberId = 1001;
            return true;
        }
        printf("[-] Error opening %s for reading.\n", MEMBERS_FILE);
        return false;
    }

    if (fread(&count, sizeof(count), 1, fp) != 1 ||
        fread(&nextId, sizeof(nextId), 1, fp) != 1 ||
        count < 0 || count > MAX_MEMBERS ||
        (count > 0 &&
         fread(loadedMembers, sizeof(Member), (size_t)count, fp) != (size_t)count)) {
        fclose(fp);
        printf("[-] Member data file is incomplete or corrupted.\n");
        return false;
    }

    if (fclose(fp) != 0) {
        printf("[-] Error closing member data file.\n");
        return false;
    }

    if (count > 0) {
        memcpy(sys->members, loadedMembers, (size_t)count * sizeof(Member));
    }
    sys->memberCount = count;
    sys->nextMemberId = nextId;
    return true;
}

/* Save workouts to binary file without truncating the existing file first. */
bool saveWorkouts(const GymSystem *sys) {
    char temporaryPath[sizeof(WORKOUTS_FILE) + 5];
    FILE *fp;
    bool writeOk = true;

    if (!sys || sys->workoutCount < 0 || sys->workoutCount > MAX_WORKOUTS) {
        return false;
    }

    initFileStorage();
    snprintf(temporaryPath, sizeof(temporaryPath), "%s.tmp", WORKOUTS_FILE);

    fp = fopen(temporaryPath, "wb");
    if (!fp) {
        printf("[-] Error opening temporary workout file for writing.\n");
        return false;
    }

    if (fwrite(&sys->workoutCount, sizeof(sys->workoutCount), 1, fp) != 1 ||
        fwrite(&sys->nextWorkoutId, sizeof(sys->nextWorkoutId), 1, fp) != 1) {
        writeOk = false;
    }

    if (writeOk && sys->workoutCount > 0 &&
        fwrite(sys->workouts, sizeof(WorkoutLog), (size_t)sys->workoutCount, fp)
            != (size_t)sys->workoutCount) {
        writeOk = false;
    }

    return finishTemporaryFile(fp, temporaryPath, WORKOUTS_FILE, writeOk);
}

/* Load workouts only after validating the complete record section. */
bool loadWorkouts(GymSystem *sys) {
    FILE *fp;
    int count;
    int nextId;
    WorkoutLog loadedWorkouts[MAX_WORKOUTS];

    if (!sys) return false;
    initFileStorage();

    fp = fopen(WORKOUTS_FILE, "rb");
    if (!fp) {
        if (errno == ENOENT) {
            sys->workoutCount = 0;
            sys->nextWorkoutId = 5001;
            return true;
        }
        printf("[-] Error opening %s for reading.\n", WORKOUTS_FILE);
        return false;
    }

    if (fread(&count, sizeof(count), 1, fp) != 1 ||
        fread(&nextId, sizeof(nextId), 1, fp) != 1 ||
        count < 0 || count > MAX_WORKOUTS ||
        (count > 0 &&
         fread(loadedWorkouts, sizeof(WorkoutLog), (size_t)count, fp)
             != (size_t)count)) {
        fclose(fp);
        printf("[-] Workout data file is incomplete or corrupted.\n");
        return false;
    }

    if (fclose(fp) != 0) {
        printf("[-] Error closing workout data file.\n");
        return false;
    }

    if (count > 0) {
        memcpy(sys->workouts, loadedWorkouts,
               (size_t)count * sizeof(WorkoutLog));
    }
    sys->workoutCount = count;
    sys->nextWorkoutId = nextId;
    return true;
}

/* Save both members and workouts. */
bool saveAllData(const GymSystem *sys) {
    if (!sys) return false;

    bool membersSaved = saveMembers(sys);
    bool workoutsSaved = saveWorkouts(sys);
    return membersSaved && workoutsSaved;
}

/* Load both members and workouts. */
bool loadAllData(GymSystem *sys) {
    if (!sys) return false;

    bool membersLoaded = loadMembers(sys);
    bool workoutsLoaded = loadWorkouts(sys);
    return membersLoaded && workoutsLoaded;
}

/* Copy a binary file and report read, write, and close errors. */
static bool copyBinaryFile(const char *srcPath, const char *dstPath) {
    FILE *src = fopen(srcPath, "rb");
    FILE *dst;
    char buffer[4096];
    size_t bytes;
    bool copyOk = true;

    if (!src) return false;

    dst = fopen(dstPath, "wb");
    if (!dst) {
        fclose(src);
        return false;
    }

    while ((bytes = fread(buffer, 1, sizeof(buffer), src)) > 0) {
        if (fwrite(buffer, 1, bytes, dst) != bytes) {
            copyOk = false;
            break;
        }
    }

    if (ferror(src)) copyOk = false;
    if (fclose(src) != 0) copyOk = false;
    if (fclose(dst) != 0) copyOk = false;

    if (!copyOk) {
        remove(dstPath);
    }
    return copyOk;
}

/* Create backups of existing data files. */
bool createDataBackup(void) {
    bool membersBackedUp;
    bool workoutsBackedUp;

    initFileStorage();
    membersBackedUp = copyBinaryFile(MEMBERS_FILE, "data/members_backup.dat");
    workoutsBackedUp = copyBinaryFile(WORKOUTS_FILE, "data/workouts_backup.dat");

    if (membersBackedUp && workoutsBackedUp) {
        printf("[+] Member and workout backups created successfully in 'data/'.\n");
        return true;
    }

    if (membersBackedUp || workoutsBackedUp) {
        printf("[!] Only one data file was backed up. Check that both files exist.\n");
        return false;
    }

    printf("[-] No existing data files could be backed up.\n");
    return false;
}

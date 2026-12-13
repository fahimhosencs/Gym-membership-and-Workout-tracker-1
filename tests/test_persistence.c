#define _POSIX_C_SOURCE 200809L
#include "fileio.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>

static void makeSampleSystem(GymSystem *sys) {
    memset(sys, 0, sizeof(*sys));
    sys->memberCount = 1;
    sys->nextMemberId = 1002;
    Member *m = &sys->members[0];
    m->id = 1001;
    strcpy(m->name, "Persistence Test Member");
    m->age = 25;
    strcpy(m->gender, "Other");
    strcpy(m->phone, "01700000000");
    strcpy(m->address, "Test Address");
    m->joinDate = (Date){13, 12, 2026};
    m->plan = PLAN_MONTHLY;
    m->expiryDate = (Date){13, 1, 2027};
    m->lastPaymentAmount = 30.0;
    m->lastPaymentDate = m->joinDate;
    m->isActive = 1;

    sys->workoutCount = 1;
    sys->nextWorkoutId = 5002;
    WorkoutLog *w = &sys->workouts[0];
    w->workoutId = 5001;
    w->memberId = 1001;
    strcpy(w->exerciseName, "Bench Press");
    w->sets = 3;
    w->reps = 10;
    w->weight = 40.0;
    w->duration = 45;
    w->date = m->joinDate;

    sys->paymentCount = 1;
    sys->nextPaymentId = 2;
    PaymentRecord *p = &sys->payments[0];
    p->paymentId = 1;
    p->memberId = 1001;
    p->amount = 30.0;
    p->date = m->joinDate;
    p->plan = PLAN_MONTHLY;
    strcpy(p->note, "Initial payment");
}

int main(void) {
    char tempDir[] = "/tmp/gym-tracker-test-XXXXXX";
    assert(mkdtemp(tempDir) != NULL);
    assert(chdir(tempDir) == 0);

    GymSystem original, loaded;
    makeSampleSystem(&original);
    memset(&loaded, 0, sizeof(loaded));
    initFileStorage();

    assert(saveAllData(&original));
    assert(loadAllData(&loaded));
    assert(loaded.memberCount == 1);
    assert(loaded.workoutCount == 1);
    assert(loaded.paymentCount == 1);
    assert(strcmp(loaded.members[0].name, "Persistence Test Member") == 0);
    assert(strcmp(loaded.workouts[0].exerciseName, "Bench Press") == 0);
    assert(loaded.payments[0].amount == 30.0);

    assert(createDataBackup());
    strcpy(loaded.members[0].name, "Changed After Backup");
    assert(saveAllData(&loaded));
    assert(restoreDataBackup(&loaded));
    assert(strcmp(loaded.members[0].name, "Persistence Test Member") == 0);

    FILE *fp = fopen("data/workouts.dat", "wb");
    assert(fp != NULL);
    assert(fwrite("bad", 1, 3, fp) == 3);
    assert(fclose(fp) == 0);
    assert(!loadAllData(&loaded));

    assert(restoreDataBackup(&loaded));
    assert(loaded.workoutCount == 1);
    assert(strcmp(loaded.workouts[0].exerciseName, "Bench Press") == 0);

    puts("PASS: save/load, payment ledger, backup/restore, and corrupt-file rejection");
    return 0;
}

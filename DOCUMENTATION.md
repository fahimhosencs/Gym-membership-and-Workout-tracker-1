# Council of Kangs: Gym Membership and Workout Tracker
## Comprehensive Technical Documentation and System Specification

---

### Document Information
- **Project Title:** Gym Membership and Workout Tracker in C
- **Team Name:** Council of Kangs
- **Implementation Language:** C (C99 / C11 Standard)
- **Target OS / Environment:** Cross-platform (Windows / MinGW / Linux / POSIX)
- **Development Date:** 2026-11-19
- **Team Members & Responsibilities:**
  1. **Fahim Hossen** (Student ID: `41250202903`): Member Management Module, Persistence & File Handling
  2. **Abdur Rahman Sakib** (Student ID: `41250202862`): Membership Plans, Payment Tracking & Expiry Logic
  3. **Mustakim Billah Mezba** (Student ID: `41250202824`): Workout Tracker, Reports, Analytics & Testing

---

## 1. Introduction and Objectives

Small to mid-sized fitness centers frequently depend on traditional manual record registers or disparate spreadsheets. This approach can lead to:
- Lost or illegible customer records.
- Missed renewal notices and uncollected membership dues.
- Inability for fitness members to visualize progress or record personal records (PRs).
- Data loss or accidental corruption.

The **Gym Membership and Workout Tracker** is a course-project application with console and Windows GUI interfaces built in pure **C**. It offers a structured, reliable, and high-performance system for both gym staff and athletes, featuring:
1. **Menu-Driven Interactive Interface:** Intuitive role-based menus (Administrator Dashboard and Member Self-Portal).
2. **Deterministic Expiry Calculations:** Leap-year compliant date mathematics that project accurate expiry dates across Monthly, Quarterly, Half-Yearly, and Yearly terms.
3. **Comprehensive Workout & PR Logging:** Detailed workout sets, reps, load, and duration logging, paired with automatic Personal Best analysis.
4. **Binary Data Persistence:** High-speed `fread` / `fwrite` serialization storing records reliably across application restarts.
5. **Payment Ledger and Reporting:** Individual payment transactions are stored separately and used for revenue totals.
6. **Text-Based Reporting:** Printable summary dossiers can be exported to plain text.

---

## 2. System Architecture & Modular Design

The application follows the **Separation of Concerns (SoC)** principle, isolating database persistence, core domain logic, utilities, and user presentation into distinct compilation units.

```
+-------------------------------------------------------------------------------+
|                                  src/main.c                                   |
|       (Role-Based Navigation: Admin Dashboard, Member Self-Portal, Exit)      |
+-------------------+-----------------------------------+-----------------------+
                    |                                   |
    +---------------+---------------+   +---------------+---------------+
    |         ADMIN MODULES         |   |         MEMBER PORTAL         |
    +---------------+---------------+   +---------------+---------------+
    | - Member Management (member.c)|   | - Profile & Expiry Status     |
    | - Membership & Fees (membership.c)  |   | - Log Workout Session         |
    | - Workout Management          |   | - View Workout History        |
    | - Business Reports (reports.c)|   | - View Personal Bests (PRs)   |
    | - Backup & Password Security  |   | - Export Member Dossier       |
    +---------------+---------------+   +---------------+---------------+
                    |                                   |
+-------------------+-----------------------------------+-----------------------+
|                       SHARED PERSISTENCE & UTILITIES                          |
|  - fileio.c: Binary Serialization (members.dat, workouts.dat, payments.dat, backups)        |
|  - utils.c : Leap-year calculation, date arithmetic, safe input sanitizers   |
|  - auth.c  : PBKDF2-HMAC-SHA256 admin password verification and password input              |
+-------------------------------------------------------------------------------+
```

---

## 3. Data Structures and Entity Schemas (`include/common.h`)

Core records use fixed-size binary structures for predictable storage footprints. The payment ledger is a separate collection in the system context.

### 3.1 Date Structure
```c
typedef struct {
    int day;    /* 1 - 31 */
    int month;  /* 1 - 12 */
    int year;   /* e.g., 2026 */
} Date;
```

### 3.2 Plan Enumeration
```c
typedef enum {
    PLAN_MONTHLY = 1,      /* 1 Month  - $30.00 */
    PLAN_QUARTERLY = 2,    /* 3 Months - $80.00 */
    PLAN_HALF_YEARLY = 3,  /* 6 Months - $150.00 */
    PLAN_YEARLY = 4        /* 12 Months- $270.00 */
} PlanType;
```

### 3.3 Member Entity
```c
typedef struct {
    int id;                      /* Unique auto-increment ID (starts 1001) */
    char name[64];               /* Member full name */
    int age;                     /* Age in years */
    char gender[12];             /* Gender string */
    char phone[20];              /* Contact phone number */
    char address[100];           /* Residential address */
    Date joinDate;               /* Initial membership registration date */
    PlanType plan;               /* Active subscription tier */
    Date expiryDate;             /* Calculated expiration date */
    double lastPaymentAmount;    /* Last recorded transaction fee */
    Date lastPaymentDate;        /* Date of last transaction */
    int isActive;                /* 1 = active, 0 = soft-deleted */
} Member;
```

### 3.4 Workout Log Entity
```c
typedef struct {
    int workoutId;               /* Unique workout record ID (starts 5001) */
    int memberId;                /* Foreign key referencing Member.id */
    char exerciseName[50];       /* Exercise designation (e.g., Bench Press) */
    int sets;                    /* Number of sets completed */
    int reps;                    /* Repetitions per set */
    double weight;               /* Resistance in kilograms (0 for bodyweight) */
    int duration;                /* Session duration in minutes */
    Date date;                   /* Date exercise was performed */
} WorkoutLog;
```

### 3.5 Payment Transaction Entity

Payment transactions are stored separately in payments.dat so each renewal and manual payment can be retained without changing the legacy Member record layout. Each record stores a payment ID, member ID, amount, date, plan, and note.

### 3.6 Global System Context
```c
typedef struct {
    Member members[500];         /* Member collection (capacity: 500) */
    int memberCount;             /* Current active record count */
    WorkoutLog workouts[2000];   /* Workout collection (capacity: 2000) */
    int workoutCount;            /* Current workout log count */
    int nextMemberId;            /* Auto-increment counter for members */
    int nextWorkoutId;           /* Auto-increment counter for workouts */
    PaymentRecord payments[MAX_PAYMENTS]; /* Payment transaction ledger */
    int paymentCount;
    int nextPaymentId;
} GymSystem;
```

---

## 4. Module Specifications & Team Allocation

### 4.1 Member Management Module (`src/member.c`)
- **Owner:** Fahim Hossen (41250202903)
- **Functions:**
  - `addMemberUI`: Prompts for demographic details, assigns the next ID, registers subscription plan, calculates expiry, and persists record to disk.
  - `viewAllMembersUI`: Formats all active members into an ASCII-aligned table containing ID, Name, Phone, Plan, Joined Date, Expiry Date, and Status.
  - `searchMemberUI`: Supports multi-mode search:
    - Primary key lookup by Member ID.
    - Substring matching on Member Name (case-insensitive via `stringContainsCaseInsensitive`).
  - `updateMemberUI`: Selective updates of name, age, phone number, and address.
  - `deleteMemberUI`: Soft-delete implementation (`isActive = 0`) to preserve historical integrity for workout logs.

### 4.2 Membership & Expiry Logic Module (`src/membership.c`)
- **Owner:** Abdur Rahman Sakib (41250202862)
- **Functions:**
  - `calculateExpiryDate`: Projects future expiration date using calendar-accurate month offsets.
  - `getMembershipStatus`: Evaluates a member's subscription status against current system date:
    - `STATUS_EXPIRED`: `expiryDate < currentDate`
    - `STATUS_EXPIRING_SOON`: `0 <= (expiryDate - currentDate) <= 7 days`
    - `STATUS_ACTIVE`: `(expiryDate - currentDate) > 7 days`
  - `renewOrUpgradeMembershipUI`: Seamlessly extends active members from their existing expiration date, or resets from today for expired members.
  - `viewMembershipsByStatusUI`: Granular filtering by active, expiring soon, and expired statuses.

### 4.3 Workout Tracking & Reporting Module (`src/workout.c` & `src/reports.c`)
- **Owner:** Mustakim Billah Mezba (41250202824)
- **Functions:**
  - `logWorkoutUI`: Records session details (exercise, sets, reps, weight, duration, date).
  - `viewWorkoutHistoryUI`: History inspection with filters by workout date or exercise name.
  - `viewPersonalBestsUI`: Aggregates distinct exercises and identifies the maximum weight for each exercise; reps are used as a tie-breaker. The console and GUI implementations use bounded exercise-name copies.
  - Workout-history, personal-best, and delete flows validate the system pointer and workout-count range before accessing the array.
  - Workout creation and deletion restore in-memory state if persistence fails.
  - `viewOverallStatisticsUI`: High-level business intelligence dashboard displaying member distribution, total revenue, and workout counts.
  - `exportGymSummaryReportToFile`: Formats and outputs the complete gym registry and financial breakdown into `gym_summary_report.txt`.
  - `exportMemberReportToFile`: Generates an individual athlete dossier into `member_report_<id>.txt`.

---

## 5. Core Mathematical & Algorithmic Procedures

### 5.1 Leap Year & Days-In-Month Calculation
The Gregorian calendar leap year rule is enforced:
$$\text{isLeapYear}(Y) = (Y \pmod{400} == 0) \lor ((Y \pmod{4} == 0) \land (Y \pmod{100} \neq 0))$$

```c
int getDaysInMonth(int month, int year) {
    static const int daysPerMonth[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    if (month == 2 && isLeapYear(year)) return 29;
    return daysPerMonth[month - 1];
}
```

### 5.2 Month-Addition Algorithm
When adding $M$ months to date $(D, M_0, Y_0)$:
1. $\text{TotalMonths} = Y_0 \times 12 + (M_0 - 1) + M$
2. $Y_{\text{new}} = \lfloor \text{TotalMonths} / 12 \rfloor$
3. $M_{\text{new}} = (\text{TotalMonths} \pmod{12}) + 1$
4. $D_{\text{new}} = \min(D, \text{getDaysInMonth}(M_{\text{new}}, Y_{\text{new}}))$ (clamps end-of-month dates like Jan 31 + 1 month = Feb 28).

### 5.3 Days-Between Calculation (Julian Day Equivalent)
To determine exact elapsed days without timezone drift, dates are mapped onto an astronomical day offset:
$$m' = (M + 9) \pmod{12},\quad y' = Y - \lfloor m' / 10 \rfloor$$
$$\text{DayNumber} = 365 y' + \lfloor y' / 4 \rfloor - \lfloor y' / 100 \rfloor + \lfloor y' / 400 \rfloor + \lfloor (306 m' + 5) / 10 \rfloor + (D - 1)$$

---

## 6. Persistence & File Safety

1. **Validated Atomic Storage:**
   Member, workout, and payment files use a versioned header containing a magic signature, format version, record size, record count, and next ID. Loaders also recognize the previous two-integer legacy header, so existing files remain readable. On the next successful save, legacy files are rewritten in the current versioned format. Updates are written to temporary files and replace the prior file only after a successful write and flush. Loaders reject unsupported versions, record-size mismatches, invalid counts, invalid records, duplicate IDs, incomplete records, and trailing data.
2. **Coordinated transaction recovery:**
   Registration, renewal, manual-payment, and other coordinated data-save operations use a recovery journal and pre-transaction snapshots before replacing the related data files. On startup, an interrupted transaction can be recovered from the journal. This improves consistency after an interrupted process, but it is not a guarantee against every hardware, filesystem, or power-loss failure.
3. **Automated backup archive (`createDataBackup`):**
   Creates a single archive at `data/database_backup.dat` containing the members, workouts, and payment ledger. The archive is written through a temporary file and validated before it is published. Restore validates the archive and its records before replacing live data.
4. **Input sanitization:**
   Replaces unsafe `scanf("%s")` constructs with `fgets()` combined with length validation, whitespace trimming, and numeric validation (`strtol` / `strtod`).

---

## 7. Compilation & Verification Instructions

### Windows
Install MinGW-w64 GCC, then run `build.bat` from the project root. It builds the console and Win32 GUI applications and links the Windows BCrypt library.

### POSIX CLI (Linux/macOS)
Install GCC, Make, and the OpenSSL development package, then run:
```bash
make clean all
make run-cli
```
The Win32 GUI is Windows-only. POSIX builds compile the CLI target.

---

## 8. Test Plan and Verification Status

| Test ID | Test Description | Input Data | Expected Output | Status |
|---|---|---|---|---|
| TC-01 | First-run admin setup | Create and confirm a password of at least 12 characters | PBKDF2 hash saved; login accepts the password | MANUAL TEST REQUIRED |
| TC-02 | Admin Auth Failure | `wrongpass` | Access denied, attempt count decrements | MANUAL TEST REQUIRED |
| TC-03 | Member Registration | John Doe, 25, Male, Plan: Yearly | Member ID assigned, expiry set to +12 months | MANUAL TEST REQUIRED |
| TC-04 | Leap Year Handling | Join: 2024-02-28, Plan: 1 Month | Expiry: 2024-03-28 | MANUAL TEST REQUIRED |
| TC-05 | Expiry Status Alert | Expiry in 4 days | Marked as "Expiring Soon" | MANUAL TEST REQUIRED |
| TC-06 | Workout Logging | Registered member, Bench Press, 4x10, 80kg | Workout record saved | MANUAL TEST REQUIRED |
| TC-07 | Personal Best Calc | Log 80kg, then 90kg, then 85kg | Personal Best outputs 90kg for Bench Press | MANUAL TEST REQUIRED |
| TC-08 | Persistence Verification | Terminate program & relaunch | Previous members and workouts load intact | COVERED BY PERSISTENCE TEST; MANUAL UI CHECK REQUIRED |
| TC-09 | Report File Export | Trigger summary export | `gym_summary_report.txt` written with formatted tables | MANUAL TEST REQUIRED |
| TC-10 | Payment Ledger | Register a member, renew, and record a manual payment | Each transaction is retained and the report total equals their sum | COVERED BY PERSISTENCE TEST; MANUAL UI CHECK REQUIRED |
| TC-11 | Corrupt Database Guard | Truncate a data file | Startup stops without overwriting the existing files | COVERED BY PERSISTENCE TEST |
| TC-12 | Legacy Format Migration | Open a valid database using the previous header format, then save | Existing records load; next save writes the versioned header | MANUAL TEST REQUIRED |
| TC-13 | Interrupted Member/Payment Transaction | Simulate interruption after one file replacement while a valid transaction journal and snapshots exist | Startup restores the pre-transaction files before loading | MANUAL / FAULT-INJECTION TEST REQUIRED |
| TC-14 | Workout Analytics Date Boundaries | Select a one-day range containing one workout | Only records on the selected date are counted | AUTOMATED TEST |
| TC-15 | Workout Analytics Member Isolation | Include another member's workout in the same period | Other member's record is excluded | AUTOMATED TEST |
| TC-16 | Training Volume Calculation | 3 sets × 10 reps × 50 kg and 4 × 8 × 60 kg | Total weighted volume = 3,420 kg-reps | AUTOMATED TEST |
| TC-17 | Empty Workout Period | Select a valid period with no matching workouts | All metrics return zero without an error | AUTOMATED TEST |
| TC-18 | Invalid Analytics Input | Reverse the date range or provide invalid date/member/count values | Calculation rejects invalid request | AUTOMATED TEST |
| TC-19 | Unique Workout-Day Session Count | Log multiple exercises for one member on the same date | All exercise metrics are included, but the date counts as one session | AUTOMATED TEST |\n| TC-20 | Non-Finite Workout Weight | Supply NaN or infinity as a stored weight | Invalid record is skipped and report totals remain finite | AUTOMATED TEST |


## 9. Workout and Reporting Verification

The regression test in `tests/test_persistence.c` exercises the persistence layer used by the workout and reporting modules. It verifies member/workout/payment save-load round trips, creation of a complete backup, restoration of a known snapshot, and rejection of a corrupted workout database. The test runs in an isolated temporary directory and does not touch a developer's real gym data.

GitHub Actions builds the CLI on Linux, builds both CLI and Win32 GUI with MinGW on Windows, and runs the persistence regression test. A passing CI run is required before treating the changes as verified. Manual Windows GUI interaction remains a separate check.


## 10. Date-Range Training Volume Analytics

The workout module exposes `calculateMemberWorkoutAnalytics`, a reusable calculation function that validates the system pointer, member ID, date values, date ordering, and workout-count bounds before reading records. The selected date interval is inclusive. Records for other members or outside the requested dates are excluded.

For each valid matching workout, the calculation accumulates sets, repetitions (`sets × reps`), minutes, and external-load volume (`sets × reps × weight in kg`). A session is defined as one unique workout date; multiple exercise logs on the same date contribute to totals but count as one session because the data model has no visit/session ID or time-of-day field. Metrics outside the workout logger's accepted ranges are skipped, and non-finite weights (NaN or infinity) are rejected. The console UI is available from **Admin Dashboard → Workout Tracker → Training Volume & Workload Report**. Bodyweight-only resistance is not counted because it is not represented in the current data model.

`tests/test_workout_analytics.c` covers inclusive date boundaries, multiple exercise logs on one date, unique workout-day counting, member isolation, empty date ranges, volume arithmetic, invalid dates, reversed ranges, invalid IDs, null pointers, NaN/infinite weights, and corrupt workout counts. Run it using `make test-workout`; the Linux CI workflow runs this target automatically.

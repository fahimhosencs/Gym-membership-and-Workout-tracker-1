# Gym Membership and Workout Tracker in C

A C-based application for managing gym members, membership plans, payments, and workout records. The project includes a Windows graphical interface and a command-line interface.

## Project Information

- **Team:** Council of Kangs
- **Language:** C (C99)
- **GUI:** Windows API (Win32)
- **Storage:** Versioned binary files with validation, recovery journaling, and atomic backup/restore

### Team Members

| Name | Student ID | Responsibility |
|---|---|---|
| Fahim Hossen | 41250202903 | Member management and file handling |
| Abdur Rahman Sakib | 41250202862 | Membership plans, payments, and expiry calculations |
| Mustakim Billah Mezba | 41250202824 | Workout tracking, reports, and testing |

## Project Overview

The application is designed to help a gym keep track of its members and their activity. It supports member registration, membership renewals, expiry-date calculations, workout logging, personal records, and report generation.

Member, workout, and payment information is stored in validated binary data files. Coordinated updates use a recovery journal, and backup/restore uses a single validated archive.

## Application Interfaces

The project provides two interfaces:

### 1. Graphical User Interface

The Windows GUI is built using the Win32 API and the C programming language. It provides:

- Member registration, search, and management
- Membership plan selection and renewal
- Workout logging and history
- Personal best records
- Reports and data backup

### 2. Command-Line Interface

The console version provides a menu-based way to use the member management, membership, workout, and reporting features. The Workout Tracker includes a date-range Training Volume & Workload Report with session, set, repetition, duration, and weighted-volume totals.

## Project Structure

```text
teamkangs/
|
├── build.bat
├── Makefile
├── README.md
├── DOCUMENTATION.md
|
├── bin/
|   ├── gym_tracker_gui.exe
|   └── gym_tracker.exe
|
├── data/
|   ├── members.dat
|   ├── workouts.dat
|   ├── payments.dat
|   ├── admin_pass.dat
|   └── database_backup.dat
|
├── include/
|   ├── common.h
|   ├── utils.h
|   ├── fileio.h
|   ├── auth.h
|   ├── member.h
|   ├── membership.h
|   ├── workout.h
|   └── reports.h
|
└── src/
    ├── gui_main.c
    ├── main.c
    ├── utils.c
    ├── fileio.c
    ├── auth.c
    ├── member.c
    ├── membership.c
    ├── workout.c
    └── reports.c
```

## Build and Run

### Windows

Make sure GCC is installed and available in your system PATH. Open a terminal in the project directory and run:

```cmd
build.bat
```

The batch file builds the application. Follow the messages shown in the terminal to see whether compilation completed successfully.

### Compile with GCC

Create the output and data directories if they do not already exist:

```bash
mkdir bin
mkdir data
```

Build the console application:

```bash
gcc -Wall -Wextra -std=c99 -Iinclude src/main.c src/utils.c src/fileio.c src/auth.c src/member.c src/membership.c src/workout.c src/reports.c -lcrypto -o bin/gym_tracker
```

Run it on Linux or macOS:

```bash
./bin/gym_tracker
```

On Windows, run the generated executable from the terminal:

```cmd
bin\gym_tracker.exe
```

### Build the Windows GUI

The GUI uses the Win32 API and Windows common controls. With a MinGW-w64 GCC toolchain, compile the GUI source files and link the required Windows libraries:

```bash
gcc -Wall -Wextra -std=c99 -Iinclude src/gui_main.c src/utils.c src/fileio.c src/auth.c src/member.c src/membership.c src/workout.c src/reports.c -o bin/gym_tracker_gui.exe -lcomctl32 -lgdi32 -lbcrypt
```

### Code::Blocks

1. Open Code::Blocks and create a C project, or open the existing project if one is provided.
2. Add the required source files from the `src/` directory.
3. Add the `include/` directory to the compiler search paths.
4. Build and run the project.

## Login and Password Security

- On first launch, create an administrator password of at least 12 characters. There is no hard-coded default password.
- New passwords are stored as salted PBKDF2-HMAC-SHA256 hashes (210,000 iterations), not as plaintext.
- Existing legacy plaintext password files are upgraded to a salted hash after a successful login. If your old installation used the former default password, change it immediately through the CLI Admin Dashboard's Change Admin Password option.
- When upgrading an older database, the new payment ledger is seeded with each member's latest saved payment; older historical transactions cannot be reconstructed.
- Windows builds use the Windows BCrypt cryptography provider. POSIX CLI builds require the OpenSSL development library and link with `-lcrypto`.
- **Member access:** Use the registered Member ID and phone number. This is basic project-level verification, not strong account authentication.

## Features

### Member Management

- Register members with an automatically assigned ID.
- Store member details such as name, age, gender, phone number, and address.
- Search for members by ID or name.
- Update member information.
- Mark member records as deleted without immediately removing them from storage.

### Membership Plans and Payments

The application includes four membership plans:

| Plan | Duration | Fee |
|---|---:|---:|
| Monthly | 1 month | $30 |
| Quarterly | 3 months | $80 |
| Half-Yearly | 6 months | $150 |
| Yearly | 12 months | $270 |

- Calculate membership expiry dates.
- Account for leap years when calculating dates.
- Show membership status as Active, Expiring Soon, or Expired.
- Renew memberships and change plans.

### Workout Tracking

- Record exercise name, sets, reps, weight, duration, and date.
- View workout history.
- Track personal bests for exercises using maximum weight, with reps as a tie-breaker.
- Roll back in-memory workout changes when a save operation fails.

### Reports and Data Backup

- View a summary of gym activity.
- Export a gym summary to `gym_summary_report.txt`.
- Export an individual member report to `member_report_<id>.txt`.
- Store a separate payment transaction history, including initial fees, renewals, and manual payments. The in-memory ledger supports up to 5,000 payment records; when full, new payments are rejected safely rather than overwriting history.
- Use versioned binary data headers while retaining compatibility with the previous file format.
- Create a single atomic backup archive at `data/database_backup.dat`. It contains members, workouts, and payments together, so a failed backup does not publish a mixture of old and new backup files.
- Restore a backup from the CLI Admin Dashboard or the Windows GUI. The archive is size-checked and every record and cross-reference is validated before live files are changed. The three-file restore uses the recovery journal so interrupted replacement can be rolled back on next startup.
- Restore replaces the current members, workouts, and payment ledger with the archived snapshot. Make a fresh backup first if current data must be retained.

## Notes

- The graphical interface is designed for Windows.
- The console application is more suitable for command-line environments.
- The application uses local binary files for data storage.
- Keep backup copies of the files in the `data/` directory.


## Development Contributions

See [CONTRIBUTIONS.md](CONTRIBUTIONS.md) for module ownership, implementation work, and verification coverage. The workout and reporting contribution includes console workout tracking, PR analytics, member reports, related GUI hardening, and persistence regression tests.


## Workout Analytics

From **Admin Dashboard → Workout Tracker → Training Volume & Workload Report**, select a member and an inclusive start/end date range. The report calculates:
- Number of workout sessions (unique workout dates; multiple exercise logs on one date count as one session)
- Total sets and repetitions
- Total workout duration
- Weighted training volume, calculated as sets × reps × external weight (kg)
- Average weighted volume per session

Bodyweight-only exercise load is not included because the application does not store bodyweight or a separate resistance value for those exercises.

Run the automated analytics test with:

```bash
make test-workout
```

## Automated Verification

GitHub Actions checks the Linux CLI build, persistence and backup regression tests, workout analytics unit tests, and Windows CLI/GUI builds on pull requests.

To run the workout analytics tests locally:

```bash
make test-workout
```

To run the persistence regression test on Linux (with the OpenSSL development package installed):

```bash
gcc -Wall -Wextra -std=c99 -Iinclude tests/test_persistence.c src/fileio.c src/utils.c -lm -o persistence_test
./persistence_test
```


## Testing and Security

See [the testing guide](docs/TESTING.md) for local build commands, automated test coverage, CI checks, and suggested manual verification. See [security notes](docs/SECURITY.md) for the protections currently implemented, known limitations, and safe-use guidance. This is an educational local application and should not be used to store real customer information.

## Project Documentation

- [User Guide](docs/USER_GUIDE.md) — administrator and member workflows, reports, and backup/restore.
- [Architecture Overview](docs/ARCHITECTURE.md) — module responsibilities, data flow, and persistence design.
- [Troubleshooting](docs/TROUBLESHOOTING.md) — common build, login, and data issues.

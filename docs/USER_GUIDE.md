# User Guide

This guide walks through the main workflows in the Gym Membership and Workout Tracker. Menu labels may differ slightly between the console and Windows GUI versions.

## 1. Start the application

### Windows

Run the provided build script from the repository root:

```cmd
build.bat
```

Then launch the generated CLI or GUI executable as appropriate. The graphical interface is Windows-only.

### Linux / POSIX CLI

Install GCC, Make, and the OpenSSL development package, then run:

```bash
make clean all
make run-cli
```

The application creates its `bin/` and `data/` directories when building.

## 2. Administrator workflow

1. On first launch, create an administrator password that meets the application's minimum length requirement.
2. Sign in to the Admin Dashboard.
3. Use Member Management to register a member, review the member list, search, update details, or mark a record as deleted.
4. Use Membership and Fees to review plans, renew or upgrade a membership, and record a manual payment.
5. Use Workout Tracker to record or review workouts and view personal-best or training-volume reports.
6. Use Reports to review gym-level statistics and export summary or member reports.

Member IDs are assigned by the application. Keep the ID available when helping a member access their portal.

## 3. Member portal

The member portal uses the registered Member ID and phone number for basic project-level verification. This is not strong authentication: a phone number is not a secret credential. Do not use this portal to protect sensitive personal information.

Depending on the available menu options, a member can review profile and membership status, record or view workout history, inspect personal bests, and export a personal report.

## 4. Membership dates and payments

The application supports Monthly, Quarterly, Half-Yearly, and Yearly plans. Expiry dates are calculated using calendar-month arithmetic and account for leap years and shorter month lengths.

The payment ledger stores individual transactions separately from the member's latest-payment summary. A renewal or manual payment should be recorded through the application so it is included in the ledger and financial reports.

## 5. Reports

- The gym summary report provides an overview of member and payment information.
- The member report exports an individual member's information and progress.
- The training-volume report uses an inclusive start and end date. Multiple exercise records on the same date count as one workout session.

Weighted training volume is calculated as sets × reps × external weight in kilograms. Bodyweight-only load is not included because bodyweight is not recorded as a separate resistance value.

## 6. Backup and restore

Create a backup before maintenance or before restoring an older snapshot. The application stores the combined archive at `data/database_backup.dat`.

Restore replaces the current member, workout, and payment data with the archived snapshot. It is not a merge operation. Make a fresh backup first if current records must be retained.

## 7. Protect project data

- Use fictional records for coursework demonstrations.
- Do not upload the `data/` directory, database files, password files, exported reports, or backups to a public repository.
- Keep backup files private; they contain the same member and payment information as the live data.
- Review [Security Notes](SECURITY.md) before using the application beyond a classroom demonstration.

# Testing Guide

This guide describes the automated checks included in the Gym Membership and Workout Tracker project and how to run them locally.

## Prerequisites

- GCC with C99 support
- GNU Make
- OpenSSL development headers and library for the POSIX CLI/persistence test
- MinGW-w64 for Windows CLI and Win32 GUI builds

## Build the CLI

On Linux or another POSIX environment with the required dependencies:

```bash
make clean all
```

To run the CLI if the Makefile target is available:

```bash
make run-cli
```

On Windows, use the provided batch build:

```cmd
build.bat
```

## Run the automated tests

### Workout analytics

```bash
make test-workout
```

The workout analytics tests cover inclusive date-range boundaries, unique workout-day counting, member isolation, empty periods, weighted-volume arithmetic, and invalid input such as reversed ranges, invalid dates/IDs, null pointers, non-finite weights, and invalid workout counts.

### Persistence and backup regression

On Linux, with the OpenSSL development package installed:

```bash
gcc -Wall -Wextra -std=c99 -Iinclude tests/test_persistence.c src/fileio.c src/utils.c -lm -o persistence_test
./persistence_test
```

This test uses an isolated temporary directory. It checks save/load round trips for member, workout, and payment data, backup creation and restoration, and rejection of a corrupted workout database. It is designed not to modify a developer's real gym data.

## Continuous integration

The GitHub Actions workflow at `.github/workflows/c-build.yml` checks the Linux CLI build, runs the persistence regression test and workout analytics tests, and builds the Windows CLI and GUI with MinGW.

A successful automated run does not replace manual testing of the Windows GUI. Record the workflow run URL and commit SHA when reporting verification results so that the tested revision is clear.

## Suggested manual checks

- Complete first-run administrator setup and verify successful and unsuccessful login attempts.
- Register a member, update the profile, search by ID/name, and verify soft deletion.
- Check membership renewal and expiry dates around month-end and leap-year boundaries.
- Record workouts, review history, and confirm personal-best tie-breaking.
- Export gym and member reports and inspect their contents.
- Create a backup, restore it in a test data directory, and verify that the restored records match the backup.
- Exercise the GUI on Windows at the screen sizes used for the demonstration.

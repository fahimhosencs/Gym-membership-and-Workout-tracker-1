# Troubleshooting

This page lists common setup and usage problems for the course-project build.

## Build problems

### GCC or Make is not found

Install a GCC toolchain and GNU Make, then confirm that both commands are available in the terminal:

```bash
gcc --version
make --version
```

On Windows, use a MinGW-w64 toolchain for the documented GCC build. The GUI requires the Win32 libraries supplied by the Windows toolchain.

### OpenSSL header or linker errors on Linux

The POSIX CLI uses OpenSSL for administrator password hashing. Install the OpenSSL development package for your distribution, then rebuild:

```bash
make clean all
```

### The GUI does not build on Linux

The graphical application uses the Windows API. This is expected: build and run the GUI on Windows with MinGW-w64. Use the CLI on Linux/POSIX systems.

## Login and member access

### Administrator password is not accepted

Check that the password is entered exactly as created. The application does not provide a universal default password. If migrating an older installation, follow the README's legacy-password note and change any old credentials immediately after successful access.

### Member portal login fails

Check the member ID and the phone number stored on that member's record. The portal uses both values for basic verification; it does not support a separate member password in the current design.

## Data and backup

### Records are missing after moving the application

The application stores its local data in the `data/` directory relative to its working directory. Launching the executable from a different working directory can make it use a different data folder. Keep the executable and intended data directory together, and confirm the current working directory before assuming records were deleted.

### Backup restore replaced newer records

Restore is a full snapshot replacement, not a merge. The previous live member, workout, and payment data are replaced by the selected archive. Always create a fresh backup before restoring an older one.

### Data files fail validation

Do not manually edit or truncate the binary `.dat` files. Preserve a copy of the affected files before attempting recovery. If a valid backup exists, use the application's restore flow. For coursework testing, use a separate test data directory and never experiment on the only copy of real records.

## Automated tests

Run the workout analytics test from the repository root:

```bash
make test-workout
```

The persistence regression test command and its prerequisites are documented in [Testing Guide](TESTING.md). A successful unit test run does not replace manual GUI testing on Windows.

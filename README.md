# Gym Membership and Workout Tracker

A console-based gym management application written in C. The project also includes a Windows GUI built with the Win32 API.

## Team

**Team:** Council of Kangs

| Member | Main responsibility |
|---|---|
| Fahim Hossen | Member management and file handling |
| Abdur Rahman Sakib | Membership plans, payments and expiry calculations |
| Mustakim Billah Mezba | Workout tracking and reports |

## Project overview

The application is designed to help a small gym manage member records and day-to-day activities from one program. It includes member registration, membership plans, workout logs, reports and file-based data storage.

The project has two interfaces:

- **Console application** — menu-driven interface.
- **Windows GUI** — desktop interface implemented with the Win32 API.

## Features

### Member management
- Add and view member records.
- Search members by ID or name.
- Update member information.
- Mark member records as deleted.

### Membership management
- Monthly, quarterly, half-yearly and yearly plans.
- Calculate membership expiry dates.
- View active, expiring and expired membership status.
- Renew or upgrade a membership plan.

### Workout tracking
- Record exercise name, sets, reps, weight, duration and date.
- Review workout history.
- Track personal bests for exercises.

### Reports and data files
- View a summary of gym membership and revenue information.
- Export gym and individual member reports to text files.
- Store application data in binary files and create backups.

## Project structure

```text
Gym-membership-and-Workout-tracker-1/
├── build.bat
├── Makefile
├── README.md
├── DOCUMENTATION.md
├── include/
│   ├── auth.h
│   ├── common.h
│   ├── fileio.h
│   ├── member.h
│   ├── membership.h
│   ├── reports.h
│   ├── utils.h
│   └── workout.h
└── src/
    ├── auth.c
    ├── fileio.c
    ├── gui_main.c
    ├── main.c
    ├── member.c
    ├── membership.c
    ├── reports.c
    ├── utils.c
    └── workout.c
```

The `bin/` and `data/` directories are created when the Windows build script runs.

## Requirements

- GCC compiler
- Windows for the GUI application
- Win32 development libraries for building the GUI

## Build and run on Windows

1. Open Command Prompt or PowerShell in the project folder.
2. Run:

```bat
build.bat
```

The script compiles the console and GUI programs and places copies of the executables in `bin/`. It then attempts to launch the GUI application.

### Compile the console application manually

Run this command from the project folder:

```bat
gcc -Wall -Wextra -std=c99 -Iinclude src\main.c src\member.c src\membership.c src\workout.c src\reports.c src\fileio.c src\auth.c src\utils.c -o gym_tracker.exe
```

Then start it with:

```bat
gym_tracker.exe
```

### Compile the GUI manually on Windows

```bat
gcc -Wall -Wextra -std=c99 -Iinclude src\gui_main.c src\member.c src\membership.c src\workout.c src\reports.c src\fileio.c src\auth.c src\utils.c -mwindows -lcomctl32 -lgdi32 -o gym_tracker_gui.exe
```

## Login

- **Admin password on a fresh setup:** `admin123`
- **Member login:** use the registered member ID and phone number.

Change the default admin password before using the application with real member information.

## Notes

- The GUI uses the Windows API and is intended for Windows.
- Application data is stored in files created by the program. Keep backups of the `data/` directory.
- Build and runtime behavior should be tested on the target computer before relying on the application.

# Gym Membership and Workout Tracker in C

**Team Name:** Council of Kangs  
**Language:** C (C99 Standard)  
**Team Members:**
- **Fahim Hossen** (Student ID: 41250202903) — Member Management Module & File Handling
- **Abdur Rahman Sakib** (Student ID: 41250202862) — Membership Plans, Payments & Expiry Logic
- **Mustakim Billah Mezba** (Student ID: 41250202824) — Workout Tracker, Reports & Testing

---

## 📌 Project Overview
The **Gym Membership and Workout Tracker** is a robust, modular console-based application written entirely in pure **C**. It solves the problem of manual paper registers and fragmented spreadsheets in small-to-mid sized gyms by centralizing member registrations, automated membership renewals/expiry calculations, daily workout logging, personal best (PR) analytics, and comprehensive management reporting with persistent binary file storage.

---

## 🚀 Two Running Modes Available

You have **two complete interfaces** built 100% in pure C:
1. **🖥️ Graphical User Interface (GUI):** [`gym_tracker_gui.exe`](file:///c:/Users/HP/teamkangs/gym_tracker_gui.exe)  
   - Built natively with **Pure C Win32 API** (`<windows.h>`, `<commctrl.h>`).
   - Clean, tabbed desktop application with interactive tables (ListViews), dialogs, real-time search, plan renewal, workout logging, and reporting.
   - Zero external libraries or C++ required!

2. **⌨️ Interactive Console Interface:** [`gym_tracker.exe`](file:///c:/Users/HP/teamkangs/gym_tracker.exe)  
   - Classic terminal-based, menu-driven interface as originally proposed.

---

## 🗂️ Project Directory Structure

```
teamkangs/
│
├── gym_tracker_gui.exe       # 🎨 Pure C Windows Graphical (GUI) App
├── gym_tracker.exe           # ⌨️ Console Terminal App
├── build.bat                 # One-click Windows build for BOTH apps
├── Makefile                  # Cross-platform Makefile
├── README.md                 # Quick start guide & summary documentation
├── DOCUMENTATION.md          # Technical architecture & user manual
│
├── bin/                      # Compiled binaries backup
│   ├── gym_tracker_gui.exe
│   └── gym_tracker.exe
│
├── data/                     # Persistent binary database files
│   ├── members.dat
│   ├── workouts.dat
│   ├── admin_pass.dat
│   ├── members_backup.dat
│   └── workouts_backup.dat
│
├── include/                  # Header definitions
│   ├── common.h
│   ├── utils.h
│   ├── fileio.h
│   ├── auth.h
│   ├── member.h
│   ├── membership.h
│   ├── workout.h
│   └── reports.h
│
└── src/                      # Source implementations in pure C
    ├── gui_main.c            # 🎨 Native Win32 GUI implementation (Pure C)
    ├── main.c                # ⌨️ Console interface implementation
    ├── utils.c               # Safe I/O, leap year, date arithmetic
    ├── fileio.c              # Binary serialization & backup engine
    ├── auth.c                # Password authentication
    ├── member.c              # Member CRUD logic
    ├── membership.c          # Expiry date computation & renewals
    ├── workout.c             # Workout logging & PR calculations
    └── reports.c             # Business intelligence & text exports
```

---

## 🚀 How to Compile and Run

### 1. Quick Run on Windows (Recommended)
Double-click `build.bat` or run it from Command Prompt / PowerShell:
```cmd
build.bat
```
This automatically compiles all C source files with GCC and launches `bin\gym_tracker.exe`.

### 2. Manual Compilation via GCC
```bash
# Create directories
mkdir bin
mkdir data

# Compile all source files
gcc -Wall -Wextra -std=c99 -Iinclude src/*.c -o bin/gym_tracker.exe

# Run the program
bin\gym_tracker.exe
```

### 3. Using Makefile (Linux / macOS / Windows MinGW)
```bash
make
make run
```

### 4. Running inside Code::Blocks
1. Open Code::Blocks -> **File** -> **New** -> **Project** -> **Console Application (C)**.
2. Add all files from `src/` to your project sources, and `include/` to project headers.
3. In **Project** -> **Build options** -> **Search directories** -> **Compiler**, add the `include` folder path.
4. Click **Build and Run (F9)**.

---

## 🔑 Default Credentials
- **Admin Password:** `admin123` (Changeable directly from the Admin Dashboard)
- **Member Access:** Log in using your registered **Member ID** and **Phone Number**.

---

## ✨ Key Features Implemented

1. **Member Management (Fahim Hossen)**
   - Add new member with auto-generated ID, personal demographics, and contact info.
   - Formatted ASCII table viewer for all members.
   - Case-insensitive search by Member ID or substring in Member Name.
   - Update member information safely.
   - Soft-delete member records.

2. **Membership Plans & Payments (Abdur Rahman Sakib)**
   - Pre-configured plans: Monthly ($30), Quarterly ($80), Half-Yearly ($150), Yearly ($270).
   - Automated leap-year aware expiry date computation.
   - Live status calculation: `Active`, `Expiring Soon (<= 7 days)`, or `Expired`.
   - Seamless plan renewal and plan upgrade workflows.

3. **Workout Tracking & Personal Bests (Mustakim Billah Mezba)**
   - Log daily workouts: Exercise name, sets, reps, weight lifted (kg), duration (minutes), date.
   - Filter workout history by date or exercise name.
   - Automatic Personal Record (PR) tracker computing maximum weight and best set/rep counts per exercise.

4. **Analytics & File Export**
   - Live gym overview: total members, active ratio, revenue generated, plan breakdown.
   - Export full gym report to `gym_summary_report.txt`.
   - Export individual member progress dossiers to `member_report_<id>.txt`.
   - One-click binary data backup mechanism.

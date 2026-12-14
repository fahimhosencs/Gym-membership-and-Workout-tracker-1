# Architecture Overview

## 1. Application shape

The project is a modular C application with two presentation layers:

- `src/main.c`: console/CLI entry point and menu navigation.
- `src/gui_main.c`: Windows GUI entry point, implemented with Win32 APIs.

Both interfaces call shared domain and persistence modules. The Windows GUI is intentionally platform-specific; the CLI is the portable interface.

## 2. Module responsibilities

| Module | Responsibility |
|---|---|
| `member.c` | Member registration, lookup, update, listing, and soft deletion |
| `membership.c` | Plan definitions, expiry calculations, membership status, renewals, and payment operations |
| `workout.c` | Workout logging/history, personal bests, and training-volume analytics |
| `reports.c` | Gym statistics and text report exports |
| `auth.c` | Administrator password setup and verification |
| `fileio.c` | Loading, saving, validation, transaction recovery, and backup/restore |
| `utils.c` | Date arithmetic, input handling, formatting, and shared utilities |

Public interfaces are declared in matching headers under `include/`. Shared record structures and capacity limits are defined in `include/common.h`.

## 3. High-level data flow

```text
CLI (main.c)                 Windows GUI (gui_main.c)
      |                               |
      +---------------+---------------+
                      |
          Shared application modules
                      |
      +---------------+----------------+
      |               |                |
   Members         Membership        Workouts
      |               |                |
      +---------------+----------------+
                      |
              Reports and analytics
                      |
              Persistence (fileio.c)
                      |
        Local versioned binary data files
        members.dat / workouts.dat / payments.dat
                      |
            Combined backup archive
```

The diagram is conceptual: both front ends share the same domain modules, while the persistence layer owns file-format validation and recovery.

## 4. Main data relationships

- A member is identified by a generated member ID.
- Each workout record stores a member ID that links it to its owner.
- Each payment record stores a member ID, amount, date, plan, and note.
- Member deletion is soft deletion so historical workout and payment references are not discarded automatically.

The application uses fixed-capacity in-memory arrays. The current capacities are declared in `include/common.h`; the application must reject or safely handle additions when a collection reaches its limit.

## 5. Persistence and recovery

Member, workout, and payment data are stored in separate versioned binary files. The persistence module validates headers and records when loading. Coordinated updates use a recovery journal and snapshots so an interrupted multi-file operation can be recovered on a later startup.

The backup feature writes the three data collections into one archive. Restore validates the archive before replacing live data. A restore is a replacement operation, not a merge.

## 6. Build and verification

- `make clean all` builds the CLI on supported POSIX environments.
- `make test-workout` runs the workout analytics unit tests.
- `.github/workflows/c-build.yml` builds the Linux CLI, runs automated regression tests, and builds the Windows CLI and GUI with MinGW.

See [Testing Guide](TESTING.md) for commands and [User Guide](USER_GUIDE.md) for application workflows.

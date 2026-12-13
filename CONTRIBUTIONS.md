# Development Contributions

Team: **Council of Kangs**

This file records the team's agreed module ownership and the implementation areas maintained for the course project.

| Team member | Primary implementation area |
|---|---|
| Fahim Hossen | Member management and shared file handling |
| Abdur Rahman Sakib | Membership plans, payments, and expiry calculations |
| Mustakim Billah Mezba | Workout tracking, workout analytics, reports, GUI workout presentation, and regression verification |

## Mustakim Billah Mezba — Workout Tracking, Reports, and Testing

### Implementation files
- `src/workout.c` — workout logging, member workout history, date/exercise filtering, personal-best aggregation, workout deletion, persistence-failure recovery, and date-range training-volume analytics.
- `src/reports.c` — overall gym statistics, per-member progress analytics, and text report exports.
- `src/gui_main.c` — GUI personal-best list, workout/member display strings, and report summary presentation.
- `tests/test_persistence.c` — isolated regression test for database round trips, payment ledger persistence, backup restoration, and corrupt-file rejection.
- `tests/test_workout_analytics.c` — unit tests for date-range filtering, volume arithmetic, member isolation, and invalid-input guards.
- `include/workout.h` — public workout analytics result type and calculation interface.
- `src/main.c` — Workout Tracker menu integration for the new report.
- `Makefile` — repeatable `make test-workout` test target.
- `.github/workflows/c-build.yml` — automated Linux CLI build, Windows CLI/GUI builds, and persistence regression execution.

### Engineering work
1. Added defensive validation before workout-array access and analytics.
2. Preserved the previous workout record and ID state when a delete cannot be persisted.
3. Kept personal-best aggregation bounded by the configured workout capacity, rather than an arbitrary 100-exercise limit.
4. Applied bounded string formatting/copying to relevant GUI display fields and member report filenames.
5. Kept report revenue calculations tied to the payment ledger instead of estimating lifetime revenue from the member's latest payment.
6. Added a repeatable regression test so persistence and backup behavior can be checked without using real member data.
7. Implemented an inclusive date-range training workload report showing sessions, sets, reps, minutes, total weighted volume, and average volume per session.
8. Added a reusable analytics calculation API and automated tests for date boundaries, member isolation, empty periods, arithmetic, and invalid inputs.
9. Integrated the report into the CLI Workout Tracker menu and added a Makefile/CI test target.

### Verification status
Automated checks for the new analytics feature are defined in GitHub Actions and can also be run locally with `make test-workout`. Their status must be read from the workflow run for the commit containing these changes. Manual Windows GUI interaction remains a separate check and is not claimed by this file.

# Development Contributions

Team: **Council of Kangs**

This file records the team's agreed module ownership and the implementation areas maintained for the course project.

| Team member | Student ID | Primary implementation area |
|---|---|---|
| Fahim Hossen | 41250202903 | Member management and shared file handling |
| Abdur Rahman Sakib | 41250202862 | Membership plans, payments, and expiry calculations |
| Mustakim Billah Mezba | 41250202824 | Workout tracking, workout analytics, reports, GUI workout presentation, and regression verification |

## Mustakim Billah Mezba — Workout Tracking, Reports, and Testing

### Implementation files
- `src/workout.c` — workout logging, member workout history, date/exercise filtering, personal-best aggregation, workout deletion, and persistence-failure recovery.
- `src/reports.c` — overall gym statistics, per-member progress analytics, and text report exports.
- `src/gui_main.c` — GUI personal-best list, workout/member display strings, and report summary presentation.
- `tests/test_persistence.c` — isolated regression test for database round trips, payment ledger persistence, backup restoration, and corrupt-file rejection.
- `.github/workflows/c-build.yml` — automated Linux CLI build, Windows CLI/GUI builds, and persistence regression execution.

### Engineering work
1. Added defensive validation before workout-array access and analytics.
2. Preserved the previous workout record and ID state when a delete cannot be persisted.
3. Kept personal-best aggregation bounded by the configured workout capacity, rather than an arbitrary 100-exercise limit.
4. Applied bounded string formatting/copying to relevant GUI display fields and member report filenames.
5. Kept report revenue calculations tied to the payment ledger instead of estimating lifetime revenue from the member's latest payment.
6. Added a repeatable regression test so persistence and backup behavior can be checked without using real member data.

### Verification status
Automated checks are defined in GitHub Actions. Their status must be read from the workflow run for the commit containing these changes. Manual Windows GUI interaction remains a separate check and is not claimed by this file.

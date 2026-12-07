# Security and Authentication — Area 1 Update

## Implemented in this package

- The main entry point validates the authenticated session before opening the administrative console.
- Student-role logins are denied access to the shared administrative console. This is a deliberate fail-closed control: the current screen set does not yet provide a complete student-scoped portal, so it must not expose shared student, payment, visitor, leave, or dashboard data.
- Admin-only operations remain protected: account management, CSV import, database backup and restore.
- Day-to-day hostel operations use a shared Admin/Warden/Teacher permission check, in addition to the UI affordance restrictions.
- Unknown roles map to the least-privileged role in the service model.
- Authentication service password changes target the canonical `app_users` table, require the authenticated user to change their own password, and enforce the same 12-character policy messaging as the login dialog.
- `UserRepository` now uses only `app_users`; it no longer falls back to the legacy `users` table if the canonical query fails. This prevents stale legacy accounts from being accepted through a fallback path.
- Password hashing uses salted PBKDF2-SHA256 with 310,000 iterations, a 16-byte system-random salt, and a constant-time derived-key comparison.
- Database values supplied by users are bound through prepared statements in the authentication and mutation paths. Remaining plain `Statement` queries are static SQL (no concatenated user input), mainly aggregate/dashboard queries and `LAST_INSERT_ID()` reads.

## Role policy for the current console

| Capability | Admin | Warden/Teacher/Staff | Student |
|---|---:|---:|---:|
| Open current shared admin console | Yes | Yes | No — denied until a student portal is available |
| Create/edit/delete student and room records | Yes | Yes | No |
| Room allocation and vacating | Yes | Yes | No |
| Record payments / update payment status | Yes | Yes | No |
| Resolve complaints / review leave | Yes | Yes | No |
| Manage application accounts | Yes | No | No |
| CSV student import | Yes | No | No |
| Database backup / restore | Yes | No | No |
| SMTP/system configuration controls | Yes | No | No |

## Important boundary

This update closes the current critical path where a student account could open the shared administrative UI and read all tables. It does **not** implement a student portal. A future student portal must query by the authenticated account's linked `student_id` for profile, payments, attendance, academic records, complaints and leave, and must be covered by integration tests before student access is enabled.

## Database notes

- No database migration is executed automatically.
- The canonical `app_users` table is the only application authentication source used by the integrated login dialog and service repository.
- The schema's role enum may currently contain only `ADMIN` and `STAFF`; role variants such as `WARDEN`, `TEACHER`, and `STUDENT` require a reviewed additive migration before creating such accounts. Do not alter a production database without backing it up and testing the migration first.

## Verification checklist for the developer

- [ ] Build Debug and Release with the project's Qt/MSVC kit.
- [ ] Confirm an ADMIN can open the console and manage users/backup.
- [ ] Confirm STAFF/WARDEN/TEACHER can use permitted hostel workflows but cannot manage users or backup/restore.
- [ ] Confirm a STUDENT login is denied access to the shared console.
- [ ] Confirm unknown roles and inactive accounts are denied.
- [ ] Confirm five failed password attempts trigger the configured lockout.
- [ ] Confirm password change rejects wrong current password, weak password, mismatched confirmation and changes only the current user's row.
- [ ] Confirm missing `app_users` produces a closed error; it must not fall back to `users`.
- [ ] Review all `createStatement()` usages and ensure none concatenate user-controlled text.
- [ ] Run `ctest` and database-backed authorization tests against a disposable database.

## Status

Source changes are included; this environment has not compiled or executed the Qt application. This document must not be treated as a substitute for Windows build and authorization testing. Student portal functionality remains deliberately unavailable until it can be correctly scoped.

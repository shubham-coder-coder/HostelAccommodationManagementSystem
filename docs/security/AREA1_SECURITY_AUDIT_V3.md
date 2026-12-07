# Area 1 Security Audit — v3

## Changes in this package

- Added role checks at the entry points for administrative data loaders, reports, and sensitive export/detail dialogs in `StarterWindow`.
- Added explicit staff/admin checks before displaying the alerts center, room details, visitor logs, leave requests, complaints, payment data, and student-related document exports.
- Added an Admin-only check before accessing the SMTP/email settings entry point when that method is wired in the UI.
- Removed hard-coded demo usernames/passwords from the alternate `LoginWindow` interface. Do not use fixed demo credentials in a production build.
- Kept the dedicated Student Portal routing separate from the administrative window.

## Authorization model

| Capability | Admin | Warden/Teacher | Student |
|---|---:|---:|---:|
| Admin console | Yes | Yes | No |
| Student/room/allocation/payment/complaint/visitor/leave lists | Yes | Yes | No (use own-record portal) |
| Routine hostel workflows | Yes | Yes | Own-record actions in portal only |
| Application user management | Yes | No | No |
| Database backup/restore | Yes | No | No |
| Student portal data | Not applicable | Not applicable | Own linked student ID only |

## Manual security tests to run

1. Sign in as Admin: verify all admin pages, account management, backup and restore are available.
2. Sign in as Warden/Teacher: verify daily hostel operations work, but user management, backup, restore, import and security configuration are unavailable.
3. Sign in as Student: verify the admin console never opens and only the Student Portal is displayed.
4. Use a Student account with no linked student ID: login must be denied before personal data loads.
5. Try to open `StarterWindow` with a Student session in a test harness: the window must close without loading administrative data.
6. Verify each administrative loader/export/dialog rejects an invalid or unauthorized session.
7. Test that student portal queries bind the authenticated session's linked student ID, not a user-supplied ID.
8. Test SQL-injection strings in all text inputs and verify they are stored/treated as data.
9. Verify no real password or default credential is present in source, configuration examples, logs, or ZIP contents.

## Important remaining work before Area 1 can be declared complete

This is a hardening increment, not a claim that the entire application has passed a security audit. The legacy `StarterWindow.cpp` still contains some fixed, non-user-controlled `sql::Statement` queries (for example, dashboard aggregate queries and schema/backup inspection). Fixed SQL literals are not user-input injection vectors by themselves, but the original checklist requires consistent prepared-statement use; migrate those remaining query paths and review any dynamic backup/restore SQL separately.

A source-level scan and manual role tests are still needed for every service/repository, all login paths, session expiration/logout, password-reset flows, and audit-log coverage. The project must be built and the authorization test cases executed on the target Windows/Qt/MySQL environment before security can be marked fully verified.

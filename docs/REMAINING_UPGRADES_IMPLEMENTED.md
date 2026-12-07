# Remaining-upgrade implementation log

This log records concrete additions in the latest source revision. It is not a substitute for build or acceptance-test evidence.

## Added in this revision

- Attendance domain model and status parser.
- Attendance repository using prepared statements for all parameterized values.
- Attendance service with Admin/Warden authorization and input validation.
- Additive attendance schema migration, with no guessed foreign keys and no destructive DDL.
- CTest checks for attendance status mapping.
- Updated project status note that distinguishes implementation from unverified/incomplete work.

## Not represented as complete

- UI attendance screen and end-to-end workflow.
- Complete replacement of direct SQL in the legacy UI.
- Actual connection pool / worker-thread DB ownership.
- Full RBAC end-to-end verification against the deployed authentication schema.
- Email/PDF reporting, all model/view conversions, and Windows installer validation.
- Full compile, runtime, and integration test pass on Windows.

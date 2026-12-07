# Student Portal — Security Area 1 Completion

## Implemented in this source update

- Added a separate `StudentPortalWindow`; student sessions do not instantiate `StarterWindow`.
- Login now links a student session only through `students.user_id = app_users.user_id`. It no longer falls back to matching the login name against a student's USN.
- Student accounts without an explicit linked student row are rejected at login.
- Student pages use prepared statements and bind the authenticated `session.studentId` for every student-data query.
- Portal pages: own profile/contact summary, active room allocation, payment history, attendance, academic records, own complaints, and own leave requests.
- Student actions: submit a complaint and apply for leave. Both inserts derive `student_id` from the authenticated session; the UI does not accept a student ID.
- Complaint categories and priorities use values matching the project's `database/schema.sql` enums.
- Tables resize with the window and provide scrollbars for larger result sets.

## Security boundaries

- The portal does not expose staff-only student lists, room administration, allocations for other students, all-payment views, complaint review, leave approval, visitor management, user administration, reports, or database backup/restore.
- The student portal uses synchronous local database operations for now. Moving these operations to background workers belongs to Upgrade Area 2.
- The portal assumes the database schema has been migrated to the project's documented schema, including the `students.user_id` link and the `complaints`, `leave_requests`, `attendance_records`, `academic_records`, `payments`, `allocations`, and `rooms` tables.

## Required manual verification (use a disposable test database)

1. Create one Admin, one Warden/Teacher, and two Student users, each student linked to a different `students.user_id`.
2. Verify both students sign in and see only their own profile, payments, attendance, academic records, complaints, and leave requests.
3. Verify student A cannot view student B's records by changing visible IDs or request content; the portal contains no editable student-ID field and binds the authenticated ID in SQL.
4. Verify a Student account with no linked student row is rejected at login.
5. Verify Students cannot access the staff console, reports, visitor records, account management, backup/restore, or staff review actions.
6. Verify submitting a complaint and leave request persists records under the signed-in student's ID.
7. Verify Admin and Warden/Teacher still route to the administrative console.
8. Build Debug and Release and run the existing automated tests.

## Verification caveat

This update was source-reviewed and packaged, but it has not been compiled or run in this environment. Do not mark all of Security Area 1 complete until the Windows build and manual authorization tests above pass and the remaining legacy staff UI paths are audited.

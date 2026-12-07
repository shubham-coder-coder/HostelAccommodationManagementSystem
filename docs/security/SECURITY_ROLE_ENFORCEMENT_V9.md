# Security and role-enforcement upgrade (v9)

## Implemented in the service layer

- Student listing and generic student-ID lookups are restricted to Admin/Warden. A student may resolve only the student record linked to their own authenticated user ID.
- Room reads now require an authenticated session; room creation and updates remain Admin/Warden-only.
- Allocation listing is Admin/Warden-only. A student may retrieve only their own current allocation.
- Payment list-all is Admin/Warden-only. Student payment history/totals are scoped to the student record linked to their own account. Recording payments remains Admin/Warden-only.
- Complaint submission requires authentication and is limited to the signed-in student's own record or authorized staff. Listing all/open complaints is staff-only; student-specific complaint reads are scoped to the signed-in student.
- Leave submission requires authentication and students may submit only for their linked student record. List-all/pending is staff-only; student-specific reads are scoped to the signed-in student. Approval/rejection remains staff-only.
- Visitor reads/history and all visitor mutations require the Admin/Warden capability.
- Dashboard aggregates require Admin/Warden.
- Password change requires the signed-in user's own account and a 12-character minimum with letters and digits. Passwords continue to use salted PBKDF2-HMAC-SHA256 with 310,000 iterations and constant-time verification.

## Database statements and credentials

Repositories use Connector/C++ prepared statements for values. Remaining literal `SELECT LAST_INSERT_ID()` statements contain no user-controlled input and are not injection vectors, but should be consolidated to prepared statements in a later cleanup. Do not embed real database passwords in source or ZIPs; configure secrets locally and use a least-privilege MySQL account.

## Important limitation — audit is not a security certification

The executable entry point currently launches `AuthDialog` + `StarterWindow`, while a separate `LoginWindow`/`MainWindow` code path also exists. `StarterWindow` still contains legacy direct database queries and its own UI-level `requireAdmin` checks. Service-layer checks cannot secure code that bypasses services, and UI checks alone are not an authorization boundary. Therefore this upgrade hardens the service layer but does **not** claim every legacy screen/operation is fully enforced. The next security step is to migrate `StarterWindow` direct database operations to the protected services and consolidate to one login/session/UI path.

## Verification checklist on Windows

1. Build with the configured Qt 6 kit and Connector/C++ package.
2. Create test accounts for ADMIN, WARDEN (staff/teacher), and STUDENT; verify unknown roles fail closed.
3. Sign out and call each service entry point: it must reject access and return an authorization error.
4. As STUDENT A, attempt to request/view STUDENT B's profile, payments, complaints, leave, and allocation; all must be denied.
5. As STUDENT, attempt payment recording, room allocation, complaint resolution, leave approval, and visitor management; all must be denied.
6. As WARDEN, verify permitted operational tasks and denied admin-only account/security operations.
7. Test malformed/legacy password hashes, wrong passwords, inactive users, password changes, and SQL metacharacters in search/input fields.
8. Run all CTest tests and exercise the database flows against a disposable test schema. Do not run migrations against production without a verified backup.

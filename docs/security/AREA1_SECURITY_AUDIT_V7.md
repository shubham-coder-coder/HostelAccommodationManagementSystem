# Area 1 Security Audit — v7

## This pass

This pass closes a service-boundary authorization gap in academic-record reads and GPA calculations, and prevents a failed second login attempt from leaving a prior in-process session authenticated.

### Academic service enforcement

- `getRecordsForStudent`, `getAllRecords`, `calculateSemesterGpa`, and `calculateCumulativeGpa` now require an authenticated session.
- Student accounts may only access academic records and GPA calculations for their linked student ID; missing or invalid student links fail closed.
- Staff access is limited to roles permitted by `Session::canManageStudents()`.
- Invalid student IDs and invalid semester values are rejected before repository calls.

### Login session handling

- `AuthenticationService::login` clears any existing session before processing a new authentication attempt.
- If the next attempt fails, the old account's privileges cannot remain active in the same process.

## Manual verification checklist

Use test accounts and a disposable database.

1. Clear the session and call each academic read/GPA operation: it must return no records/no result and an authentication error.
2. Sign in as Student A and request Student B's academic records/GPA: access must be denied.
3. Sign in as a Student with no linked student ID: academic list/GPA operations must fail closed.
4. Sign in as Warden/Admin: authorized academic read and GPA operations should continue to work.
5. Sign in successfully, then attempt another login with an invalid password: `Session::instance().isAuthenticated()` must be false afterward.
6. Attempt login with blank credentials while a prior session exists: the session must remain cleared.

## Remaining Area 1 work

This pass does not claim that the entire security area is complete. Continue auditing legacy UI direct-SQL operations, every service/repository authorization boundary, role changes during active sessions, and all role/ownership combinations. Build and execute the full test matrix on the Windows Qt/MSVC environment before marking Area 1 complete.

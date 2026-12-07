# Upgrade 13 — Administrative Account Audit

## Added
- An additive `app_user_audit_log` table for administrator account-management events.
- Manage users now records account creation, role changes, password resets, and active-status toggles.
- The ADMIN-only dialog includes **View admin audit**, showing the latest 500 entries.
- Audit records include actor, action, target account, details, and timestamp. Passwords and hashes are never written to audit details.

## Required one-time database step
Run `database/admin_account_audit_additive.sql` against the same `hostel_accommodation_db` schema used by the application. The configured application database user needs `SELECT` and `INSERT` permissions on `app_user_audit_log`.

## Important limitations
- Audit logging currently happens after the account mutation, not in the same database transaction. If the audit insert fails, the UI warns that the operation may already have succeeded; verify the account state.
- This application-level log is not tamper-proof if the app's DB credentials allow UPDATE/DELETE on the audit table. For stronger assurance, grant the application account INSERT/SELECT only on this table and restrict administrator access to the DB.
- Test with a development database first. ZIP integrity was checked, but the modified C++ source has not been compiled in the user's local Qt/MSVC environment.

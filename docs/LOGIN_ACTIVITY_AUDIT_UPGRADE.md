# Upgrade 18 — Login Activity Audit

## Added
- Records successful login attempts and known failure types: unknown username, inactive account, locked account, and incorrect password.
- Stores attempted username, result, failure reason, and server timestamp.
- Uses parameterized SQL and a separate additive audit table.
- Audit writes are best-effort; a missing audit table does not block authentication.

## Database migration
Run `database/login_activity_audit_additive.sql` against `hostel_accommodation_db` before expecting events to be recorded. The migration creates only `app_login_audit`; it does not modify or delete existing hostel records.

## Privacy and limitations
The table intentionally does not store passwords, password hashes, or IP addresses. This is an operational event log, not a tamper-proof security ledger. Ensure the application database account has INSERT permission on `app_login_audit` and that administrators who review it have appropriate access.

## Later test checklist
1. Successful login creates a successful event.
2. Incorrect password creates `INVALID_PASSWORD`.
3. Unknown username creates `UNKNOWN_USERNAME`.
4. Inactive and locked accounts create their corresponding failure reason.
5. With migration absent, login still behaves as before and audit insert errors do not interrupt it.

## Status
Source and additive SQL are packaged with previous upgrades. ZIP integrity is checked; compilation and live database behavior have not been verified in the user's local Qt/MSVC environment.

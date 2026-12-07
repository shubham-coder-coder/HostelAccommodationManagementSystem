# Area 1 Security Audit — v15

## Changes in this increment

- Repository SQL exception helpers now return a generic database-operation error rather than connector messages, SQL text, error codes, or SQL state.
- Academic repository SQL exceptions use the same safe user-facing message.
- The shared legacy UI database helper no longer surfaces raw SQL or standard-exception text.
- Student portal database failures and submit failures now use feature-specific generic messages.
- Database connection failures no longer return raw Connector/C++ diagnostics to callers.

## Manual verification

1. Stop MySQL and attempt login, open the dashboard, and refresh student portal panels. Confirm messages do not include SQLSTATE, table names, host details, or connector exception text.
2. Temporarily use an invalid schema/table in a development database and verify repository errors remain generic. Restore the correct schema afterwards.
3. Submit a complaint and a leave request with the database available; verify normal success paths remain unchanged.
4. Verify the restricted development logs/diagnostics process separately before enabling detailed server-side logging; this change intentionally does not add a logging sink that could leak credentials.
5. In Qt Creator, configure and build Debug and Release, then run the authorization, password-hasher, and workflow test targets.

## Limitations / remaining Area 1 work

- Build and runtime tests were not run for this package.
- This change sanitizes user-facing error strings; it does not add a central protected diagnostic logger.
- Continue auditing every service method and legacy UI mutation for server-side authorization, including role changes during active sessions.
- Verify all student-facing queries remain scoped to the authenticated student's linked record.

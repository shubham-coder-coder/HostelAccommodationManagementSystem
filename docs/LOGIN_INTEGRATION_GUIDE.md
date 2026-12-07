# Qt login integration guide

## Required application changes
- Add an authentication service responsible for username lookup and password-hash verification.
- Use a vetted password-hashing library (prefer Argon2id). The database table only stores the encoded hash; it does not implement hashing.
- Add a login dialog before opening the main window.
- Keep the authenticated user ID and role in a small session object; do not store the password.
- On logout, clear the session and return to the login dialog.
- Add an authorization policy/service with a deny-by-default decision for protected actions.
- Check permissions in action handlers and service/DAO methods. UI button visibility is only a convenience.
- Ensure every payment status change, refund, user-management action, destructive delete, backup, and restore is authorized and audited.
- Add generic authentication errors and a delay/lockout policy for repeated failures.
- Never print secrets in diagnostics or exception logs.

## Suggested permission API
Use an explicit operation enum or named policy methods such as `canManageUsers`, `canDeleteStudent`, and `canChangePaymentStatus`. Avoid scattered string comparisons. If an action cannot establish the current user or permission, deny it.

## Before enabling login
- Verify password-hash library availability in the project's CMake configuration and target platform.
- Add automated tests for hash creation and verification, role enforcement, and lockout behavior.
- Create the first admin through a deliberate local setup/reset workflow that generates a strong hash; do not ship a shared default password.
- Ensure application startup fails closed if authentication is required but the session is absent.
- Test all routes to sensitive operations, not only visible UI controls.

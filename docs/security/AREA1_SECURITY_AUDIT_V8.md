# Area 1 Security Audit — v8

## Changes in this pass

1. **Login error disclosure reduced.** Authentication no longer returns raw database/schema errors in the login response when account lookup fails. The UI receives a generic sign-in failure message.
2. **Failed-login tracking fails closed.** If the password is wrong and the failed-attempt counter cannot be persisted, login still fails and reports a generic temporary sign-in failure rather than silently disabling lockout protection.
3. **Password change invalidates the current session.** Once a password update succeeds, the in-process `Session` is cleared and the user must authenticate again before using protected service operations.

## Manual verification checklist

- [ ] Unknown username produces a generic sign-in message, not a raw SQL exception.
- [ ] Database unavailable during account lookup does not reveal schema or connection details in the login UI.
- [ ] Incorrect password increments `failed_login_count`.
- [ ] If updating `failed_login_count` fails, login remains unsuccessful and does not create a session.
- [ ] After five consecutive failed attempts, a correct password is rejected during the lockout window.
- [ ] Correct password after the lockout expires signs in and resets the failure count.
- [ ] A successful password change clears `Session::instance().isAuthenticated()`.
- [ ] After password change, service operations fail until a fresh login succeeds.
- [ ] Failed password changes (wrong current password or database error) do not clear the session unexpectedly.

## Security status and limits

This pass improves authentication failure handling but does not establish that all of Area 1 is complete. A full source-level review and tests are still required for every legacy UI SQL path, repository access path, role-change/session revocation, and all authorization cases. Build and runtime verification remain the responsibility of the Windows Qt environment.

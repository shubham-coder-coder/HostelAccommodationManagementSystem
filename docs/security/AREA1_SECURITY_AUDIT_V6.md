# Security Area 1 — v6 logout/session hardening

## Changes in this pass

- Added an explicit Log out action to the administrative window.
- Logout asks for confirmation, clears the shared `Session` object used by services, clears the legacy window's cached `UserSession`, and closes the window. Since this is the application's primary window, closing it ends the process; the next launch must authenticate again.
- The student portal logout now also asks for confirmation before closing the primary window.
- Successful password changes now clear the shared session and close the administrative window, requiring a fresh login with the new password.
- Kept the existing current-password verification and prepared-statement update for password changes.

## Manual tests

1. Sign in as Admin, choose Log out, confirm, and verify the application closes. Relaunch and verify login is required.
2. Repeat with a Warden/Teacher account.
3. Sign in as Student, choose Log out, confirm, and verify the application closes.
4. Choose No in each logout confirmation and verify the current session remains open.
5. Change a password successfully and verify the application closes; sign in using the new password and verify the old password fails.
6. Attempt an incorrect current password and verify the password is not changed and the session remains open.
7. Cancel a password change at each prompt and verify no changes occur.

## Remaining Area 1 work (not claimed complete)

- Perform a complete service/repository authorization audit and add automated negative tests for each role.
- Review every legacy direct-SQL call in `StarterWindow.cpp`, especially mutation flows, and migrate it behind authorized services/repositories.
- Revalidate account active status and role changes during long-running sessions (or force session expiry/re-authentication).
- Review password-reset/account-management flows and ensure password changes invalidate any other sessions if multi-session support is added.
- Verify database schema requirements for login lockout fields and provide a safe migration if needed.
- Build Debug and Release and run the full permission test matrix on Windows. This source pass has not been compiled or run in this environment.

## Security notes

The logout behavior ends the process rather than returning to the login dialog. This is intentional for the current single-window application flow and ensures a fresh authentication on next launch. It does not revoke other running application instances for the same account.

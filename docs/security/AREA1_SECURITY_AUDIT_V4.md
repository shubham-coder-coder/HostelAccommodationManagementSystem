# Area 1 Security Hardening — v4

## Added in this pass

- Login now checks `app_users.locked_until` before verifying a password.
- A failed password attempt for an existing active account increments `failed_login_count` using a prepared statement.
- The fifth consecutive failed attempt sets a 15-minute lockout.
- Successful login clears the failure counter and lockout using the existing prepared `updateLastLogin` operation.
- Authentication fails closed if account lock status cannot be checked or the successful-login state cannot be updated.
- Inactive accounts receive a generic invalid-credentials response to reduce account-state disclosure.

## Manual tests

1. In a disposable database, set an active test account's `failed_login_count` to 0 and `locked_until` to NULL.
2. Enter an incorrect password four times. Confirm the account's failure count increments and no lock is set yet.
3. Enter an incorrect password a fifth time. Confirm `locked_until` is approximately 15 minutes in the future.
4. Attempt the correct password during the lock period. Confirm login is denied.
5. After the lock expires, log in with the correct password. Confirm login succeeds and both `failed_login_count` and `locked_until` are reset.
6. Set `is_active = FALSE` for a disposable account. Confirm login is denied with the same generic invalid-credentials message.
7. Simulate a database error during lock-state verification. Confirm authentication fails closed.
8. Verify login queries remain parameterized and no password is written to logs.

## Remaining scope in Area 1

This increment specifically addresses login lockout. It does not by itself complete the security area. The remaining work includes a full source audit of authorization at every service/repository boundary, reviewing all remaining legacy direct SQL and dynamic backup/restore operations, ensuring logout destroys all active windows and clears session state, and completing the test matrix on the target Windows/Qt/MySQL installation.

## Deployment note

The `app_users` table must contain `failed_login_count` and `locked_until` columns. Check the existing schema before applying any migration; do not run destructive schema changes against production data.

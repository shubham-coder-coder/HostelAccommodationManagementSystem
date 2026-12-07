# Upgrade 17 — Admin Account Unlock

## Added
- Admins can select a user in Manage users and choose **Unlock selected account**.
- Requires confirmation before clearing `failed_login_count` and `locked_until`.
- Records an `UNLOCK_ACCOUNT` event in `app_user_audit_log`.
- Refreshes the user list after the operation.
- Unlocking does not reactivate a disabled account or change its password.

## Database
Uses existing `app_users` and `app_user_audit_log` tables. No new migration is required if the authentication and audit migrations are already installed.

## Test later
1. Cause a test account to reach the configured failed-login lockout.
2. Sign in as an administrator and use Manage users → Unlock selected account.
3. Verify the user can attempt login again.
4. Verify the audit log contains `UNLOCK_ACCOUNT`.
5. Verify inactive accounts remain inactive after unlocking.

## Status
Packaged source update; ZIP integrity checked. Compilation and database integration are deferred until the full-project test phase, as requested.

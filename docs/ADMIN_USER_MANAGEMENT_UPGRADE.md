# Administrator User Management

This upgrade adds an ADMIN-only **Manage users** button to the main window.

Features:
- List accounts with role, active state, failed-login count, and creation time.
- Create ADMIN or STAFF accounts using a password of at least 12 characters.
- Passwords are stored using the same PBKDF2-HMAC-SHA256 format as login.
- Change the selected account's role.
- Activate/deactivate another account.
- The current administrator cannot deactivate their own account in this dialog.

Requirements:
- Run `database/app_users_auth_foundation_additive.sql` if the table does not exist.
- The configured database account needs SELECT, INSERT, and UPDATE privileges on `app_users`.
- Use unique usernames and share temporary passwords through a secure channel.

Limitations:
- This is a first version. It does not yet provide a password-reset flow, forced password change, or a separate audit log for account-management changes.
- Test all actions with a non-production database first. Do not distribute the database password.
- ZIP integrity can be checked here, but this package has not been compiled in the user's Qt/MSVC environment.

# Actual Login and Role-Based Access — Upgrade

## Implemented in source
- Application startup now opens a modal sign-in dialog before constructing the main window.
- If `app_users` exists and has no accounts, the dialog offers a one-time first-administrator setup flow.
- Passwords are stored as PBKDF2-HMAC-SHA256 encoded hashes with random salts, not plaintext.
- Login checks active status and a temporary lockout after repeated wrong passwords.
- The main window receives a session containing user ID, username, and role.
- `ADMIN` can use the existing mutation workflows.
- `STAFF` is read-only: mutation buttons are disabled and mutation handlers also check the role.
- Authentication failure does not open the main application window.

## Database setup required
1. Back up the database first.
2. Run `database/app_users_auth_foundation_additive.sql` against the intended hostel database using a database administrator account.
3. Ensure the application's MySQL user has SELECT, INSERT, and UPDATE privileges on `app_users`. Do not grant schema-management permissions to the application user solely for login.
4. Build and run the app. On the first launch, create the initial administrator with a strong password (minimum 12 characters).
5. Sign in with that administrator. No default username or password is shipped.

## Role model
- `ADMIN`: existing create/edit/delete and workflow actions.
- `STAFF`: view-only access to the existing tabs and report/CSV viewing/export controls.
- Unknown, missing, inactive, or failed sessions do not open the main window.

## Limitations
- This is application-level authorization. The MySQL account should still use least privilege and must not be shared with untrusted users.
- It is not a full user-management screen: adding staff accounts, changing roles, and password reset are not exposed in the GUI yet.
- The existing application uses a shared database connection helper in individual actions. For a multi-user deployment, enforce authorization in a dedicated service layer and consider per-role database accounts.
- Password hashing uses a local PBKDF2-HMAC-SHA256 implementation built on Qt's QCryptographicHash. Review current security policy before production deployment.

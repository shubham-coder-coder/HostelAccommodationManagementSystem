# Upgrade 14 — Change Own Password

## Added
- A **Change my password** button available to both ADMIN and STAFF sessions.
- Requires the current password before changing it.
- New password must be at least 12 characters, must be confirmed, and must differ from the current password.
- New password uses the same PBKDF2-HMAC-SHA256 encoded hash format as login.
- Successful change clears failed-login and lockout fields and updates `password_changed_at`.

## Database
No schema migration is required when using the existing `app_users` table created by the authentication foundation SQL.

## Testing later
1. Sign in as ADMIN and change the password.
2. Verify the new password works after restarting the app.
3. Verify the old password no longer works.
4. Repeat as STAFF.
5. Test wrong current password, mismatched confirmation, and a password shorter than 12 characters.

## Status
This source change is packaged with all previous upgrades. The ZIP was integrity-checked but not compiled in the user's local Qt/MSVC environment.

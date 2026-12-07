# Upgrade 12 — Administrator Password Reset

## Added
The ADMIN-only Manage users dialog now includes **Reset selected password**.

- Select an account and choose the reset action.
- Enter and confirm a new password (minimum 12 characters).
- The password is hashed using the same PBKDF2-HMAC-SHA256 format used by login.
- A successful reset clears failed-login count and lockout state and updates `password_changed_at`.
- No plaintext password is written to the database.

## Use
1. Build the updated project in Qt Creator.
2. Sign in as ADMIN.
3. Open Manage users, select the intended account, and reset its password.
4. Share the new password with the account holder through a secure channel; advise them not to reuse it elsewhere.

## Safety notes
- This action does not force a password change at the next login.
- Password reset actions are not yet written to a dedicated immutable audit log.
- Test in a non-production environment first. The ZIP was archive-checked, not compiled against the user's local Qt/MSVC toolchain.

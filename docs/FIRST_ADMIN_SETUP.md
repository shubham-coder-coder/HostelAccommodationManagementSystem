# First administrator setup

1. Back up your database.
2. In MySQL Workbench or an administrator SQL session, select `hostel_accommodation_db` (or the exact schema configured locally).
3. Run `database/app_users_auth_foundation_additive.sql`.
4. Grant the configured application DB user the required permissions on `app_users`:
   - SELECT
   - INSERT
   - UPDATE
5. Rebuild the Qt application and start it.
6. The login dialog will show **Create administrator** only while `app_users` contains zero accounts.
7. Choose a username of 4–80 characters using letters, numbers, dot, underscore, or hyphen. Choose a password of at least 12 characters and confirm it.
8. After account creation, sign in with those credentials.

There is no shipped/default account. If an account already exists, the first-admin creation flow is not available. Do not manually insert plaintext passwords into `password_hash`. If the table already has accounts from another prototype, review the schema/hash format before using this login implementation.

# Login and permissions — database foundation

This upgrade adds `database/auth_users_foundation_additive.sql`. It creates an `app_users` table with unique usernames, password-hash/salt fields, an explicit algorithm label, `ADMIN`/`STAFF` roles, active flag, and timestamps. It is additive (`CREATE TABLE IF NOT EXISTS`) and does not alter students, rooms, allocations, or payment records.

**Important: this is not a working login feature yet.** The current app still opens the main window without checking a user account. Do not rely on the role column as an access control boundary until authentication and authorization are wired into the application.

## Safe next steps

1. Back up the database before applying any schema change.
2. Inspect the script and confirm the database name matches the local setup.
3. Run the script only against the intended development database.
4. Do not insert plaintext passwords or reuse the MySQL database password as an application password.
5. Implement account provisioning with a vetted password KDF and random per-user salt, login verification, session state, and role checks for payment status changes and other sensitive operations.
6. Add login failure throttling and an audit log before production use.

## Verification checklist

- [ ] Confirm `app_users` exists and `username` is unique.
- [ ] Confirm no default or plaintext-password account was created.
- [ ] Confirm existing application tables and rows are unchanged.
- [ ] Do not treat this foundation as authentication; the UI integration remains outstanding.

This is schema groundwork only. Compilation and live MySQL tests have not been performed.

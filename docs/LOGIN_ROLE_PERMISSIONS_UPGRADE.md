# Upgrade 5 — Login and Role-Based Permissions

This package carries forward the full project and adds a security foundation for implementing application login and authorization.

## Honest implementation status
This is a **foundation**, not a claim that login is already wired into the Qt GUI. Do not use it as a production security boundary until authentication is integrated into application startup and permissions are checked by every protected operation. Hiding buttons alone is not authorization.

## Roles
- `ADMIN`: manage users and roles, students, rooms, allocations, fees/payments, and configuration.
- `STAFF`: routine student/room/allocation workflows and view permitted reports; payment adjustments and user management should be restricted unless explicitly approved.

Implement least privilege and deny by default. Re-check authorization in action handlers/DAO/service methods, not just in UI visibility.

## Password security
- Store only a salted password hash produced by a modern password-hashing library (Argon2id preferred; scrypt or appropriately configured PBKDF2 if Argon2id is unavailable).
- Do not store plaintext passwords, reversible encrypted passwords, or fast unsalted SHA-256/MD5 hashes.
- Do not hardcode credentials or create a default admin password in source code.
- Do not log passwords, hashes, session tokens, or database credentials.
- Require a password reset/change process; rate-limit repeated login failures.
- If the selected hashing library is not available in this build, do not silently fall back to a weak hash.

## Files added
- `database/app_users_auth_foundation_additive.sql`: additive user table. It stores a hash string only and does not create a default account.
- `docs/ROLE_PERMISSION_MATRIX.csv`: starting permission matrix.
- `docs/LOGIN_SECURITY_TEST_CASES.csv`: authentication and authorization test cases.
- `docs/LOGIN_INTEGRATION_GUIDE.md`: Qt integration checklist.

## Safe setup
1. Back up the database and use a separate test database first.
2. Review the actual MySQL schema and ID types before adding foreign keys.
3. Run the additive SQL only in the test database first.
4. Implement password hashing with a vetted library and keep secrets out of source control.
5. Add login to application startup and enforce permissions on every protected operation.
6. Test role boundaries and invalid login paths before use with real data.

This upgrade does not create a user, set a default password, or enable login by itself.

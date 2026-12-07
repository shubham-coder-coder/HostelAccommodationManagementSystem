# Upgrade 19 — Stronger Password Policy

## Added
A shared password-policy validator is now used by first-admin creation, self-service password changes, and administrator password resets.

Passwords must:
- Be at least 12 characters long.
- Contain at least one English letter and one number.
- Have no leading or trailing spaces.
- Not consist of one repeated character.
- Not match a small list of commonly guessed example passwords.

The app continues to store password hashes, not plaintext passwords. This policy is a baseline rather than a full breached-password database check. Existing accounts are not forcibly changed; the policy applies when a password is set or reset.

## Database
No schema migration is required.

## Test later
See `PASSWORD_POLICY_TESTS.csv`. This ZIP has been integrity-checked only; compilation and runtime tests remain for the final project-wide test phase.

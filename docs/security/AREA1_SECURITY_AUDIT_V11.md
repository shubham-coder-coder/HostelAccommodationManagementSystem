# Area 1 Security Audit — v11

## Change in this increment

The legacy `StarterWindow` authorization guards now re-check the authoritative `app_users` record using a prepared statement before allowing guarded administrator or staff/warden actions.

The guards deny the operation when:

- the session is missing or invalid;
- the account no longer exists or is inactive;
- the role stored in the database differs from the role cached in the window (re-login is required);
- the database cannot be reached or the account cannot be verified.

This is deliberately fail-closed. The check does not silently upgrade or downgrade the cached session role; role changes require a fresh login.

## Manual verification checklist

1. Sign in as an administrator, deactivate the account from another administrator session, then invoke a guarded action. It should be blocked.
2. Sign in as a warden, change that account's role to student from an administrator session, then invoke a guarded action. It should be blocked and request sign-out/sign-in.
3. Stop or disconnect MySQL and invoke a guarded action. The action should be blocked rather than proceeding with cached privileges.
4. Confirm an active administrator can still invoke administrator-only actions while the database is available.
5. Confirm an active warden can use staff workflows but cannot use administrator-only actions.
6. Confirm student accounts are rejected by both staff/admin guards.

## Scope and limitations

- This increment hardens UI operations that already call `requireAdmin` or `requireStaffOrAdmin`.
- It does not prove that every database mutation in the legacy UI has a guard, nor does it replace authorization checks in every service/repository entry point.
- No build, database integration test, or runtime test was run in this environment. Run the checklist against the project's actual schema before deployment.

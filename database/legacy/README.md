# Legacy SQL scripts — do not execute automatically

This folder contains scripts retained only for historical reference.

- `auth_users_foundation_additive.sql.disabled` defines an overlapping `app_users` variant and conflicts with the current `app_users_auth_foundation_additive.sql`. Do not run it.
- `rebuild_schema_clean.sql.disabled` DROPS tables and can destroy data. Do not run it against any database with records you need.

The active UI authentication path uses `app_users`; parts of the unused service/repository path still refer to `users`. A safe, fully unified migration must be planned against a database backup and verified against the real schema before changing either path. No automatic migration is included here because blindly reconciling these tables could orphan accounts or break foreign keys.

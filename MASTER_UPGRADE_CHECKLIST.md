# Master upgrade checklist and release status

This file records what is present in the source and what still needs implementation or environment-specific verification. A checkbox is checked only when the corresponding work is implemented; a release check is not considered passed merely because a script or checklist exists.

## Current assessment

This project has substantial existing functionality, but it is **not yet a verified production release**. The active UI is `src/main.cpp` → `AuthDialog` → `StarterWindow`; the student portal is a separate active UI path. Repository and service implementations exist, but the active staff UI still issues database calls directly and synchronously in `src/ui/StarterWindow.cpp`. `include/database/DatabaseTask.h` provides a worker helper, but broad UI adoption, cancellation, and duplicate-submit protection are incomplete. The app uses MySQL Connector/C++ directly, so server-side authorization is not provided by this desktop client.

## Security and authentication

- [x] Password hashing helper, authentication services, and role-aware sessions exist.
- [x] Student portal queries bind to the linked `studentId` using prepared statements.
- [x] Staff action guards re-check account active state and role at privileged UI boundaries.
- [ ] Complete a systematic authorization review of every action, export, and database operation; enforce authorization at service/repository boundaries for all workflows.
- [ ] Remove/migrate direct database access from the active UI into services and repositories.
- [ ] Audit and replace any remaining non-prepared SQL execution, including dynamically constructed SQL.
- [ ] Verify password-change policy, session expiry/invalidation, and login/logout behavior with role-specific integration tests.
- [ ] Move database access behind a trusted server/API if users must be prevented from bypassing client authorization with direct database credentials.

## Background database processing

- [x] `DatabaseManager` rejects cross-thread use of an opened connection.
- [x] `DatabaseTask` creates a fresh database manager in the worker and delivers completion on the UI context thread.
- [ ] Migrate all slow UI reads and writes to workers; current `StarterWindow` and `StudentPortalWindow` database operations are synchronous.
- [ ] Add cancellation, timeouts, stale-result handling, operation cleanup, and duplicate-submit protection to the UI workflows.
- [ ] Add progress and recoverable error states for long operations.

## Database and recovery

- [x] Database configuration template and backup/restore scripts are present.
- [x] Additive migration and read-only inspection/preflight scripts are present.
- [ ] Reconcile legacy `users` and active `app_users` relationships and verify every FK against the intended schema.
- [ ] Review all migrations against representative existing databases and prove data preservation with before/after checks.
- [ ] Exercise transaction rollback, failed connections, interrupted backup, invalid backup, and restore to a disposable schema.
- [ ] Securely store local credentials outside source and rotate any password that was previously committed or shared.

## Workflows, reports, and notifications

- [x] Student, room, allocation, payment, attendance, academic, complaint, leave, visitor, and dashboard modules exist in source.
- [x] PDF/CSV/reporting, email configuration code, and backup/restore helpers exist in source.
- [ ] Verify every workflow against the actual canonical schema and add idempotency/duplicate safeguards where needed.
- [ ] Reconcile payment totals and outstanding balances against ledger data.
- [ ] Verify exports, privacy scoping, audit trails, SMTP delivery, and optional scheduled jobs end to end.

## UI and accessibility

- [x] The active UI uses Qt layouts and scrollable regions in several key screens; tables have scrolling and interactive columns.
- [ ] Migrate remaining fixed-size/fixed-position elements where they impair resizing and small-window use.
- [ ] Verify every page and dialog at 1366×768, 1920×1080, smaller sizes, and 100%, 125%, and 150% Windows scaling.
- [ ] Complete keyboard, focus, screen-reader, contrast, empty-state, loading, and error-message review across roles.
- [ ] Remove or clearly retire duplicate legacy login/main-window paths after confirming no supported workflow depends on them.

## Automated QA and release

- [x] CMake defines offline test targets for password hashing, authorization/academic calculations, and workflow validation.
- [ ] Build Debug and Release with the supported Windows Qt/MSVC/MySQL Connector/C++ toolchain and resolve all warnings/errors.
- [ ] Run the unit suite and add MySQL integration, RBAC, concurrency, failure, and login-to-completion tests using a disposable test database.
- [ ] Complete clean-machine install, launch, configuration, backup/restore, and uninstall checks.
- [ ] Produce an installer and confirm dependency/runtime deployment on a clean Windows system.

## Packaging notes

The source ZIP should include source, SQL, tests, build helpers, and documentation. It must exclude generated build trees, binaries, IDE-local settings, backups, and populated `config/database.ini`. Create a local configuration by copying `config/database.example.ini` and supplying a least-privilege account. Do not run `database/rebuild_schema_clean.sql` or repair scripts against valuable data.

## Verification for this delivery

- Source was reviewed and the previously populated local `config/database.ini` was replaced with placeholders.
- Build/test execution and live MySQL checks were not available in this environment. The platform-specific release and workflow boxes above remain open.

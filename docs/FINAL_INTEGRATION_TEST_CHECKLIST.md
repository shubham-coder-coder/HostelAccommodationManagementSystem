# Final integration test checklist

Use a **backed-up development database**, not the only copy of live hostel records. This checklist is a manual acceptance plan; it is not evidence that the project has passed the tests.

## 1. Build and launch

- [ ] Extract the ZIP into a new folder.
- [ ] Open `CMakeLists.txt` in Qt Creator and select Qt 6.12 MSVC 2022 64-bit.
- [ ] Configure CMake; verify `mysql-concpp-config.cmake` is found.
- [ ] Build and resolve every compiler/linker error before proceeding.
- [ ] Confirm `config/database.ini` is beside the executable and contains local credentials only.
- [ ] Launch the app; confirm it opens without crashing.
- [ ] Click **Test MySQL connection** and verify the intended database is reached.

## 2. Read-only checks first

- [ ] Run `database/preflight_schema_readonly.sql` and inspect the table/column inventory.
- [ ] Run `database/integrity_diagnostics_readonly.sql`; investigate duplicate active allocations, over-capacity rooms, occupancy mismatches and orphan allocations.
- [ ] Run `database/payment_reconciliation_readonly.sql`; compare its totals with known test data.
- [ ] Do not run old destructive schema scripts against an existing database.

## 3. CRUD and workflow tests

Use clearly labelled test records and remove them only through normal app operations after recording results.

- [ ] Students: add, search, edit, refresh, delete a disposable test student.
- [ ] Rooms: add, edit, search, refresh; test a capacity reduction below current occupancy and confirm it is rejected.
- [ ] Allocations: allocate a test student; verify duplicate active allocation is rejected; test full-room rejection; vacate and verify occupancy changes exactly once.
- [ ] Payments: record a test payment; check duplicate-reference handling; export its HTML record; change status and verify the table/reports refresh.
- [ ] Complaints: create one, change status, and verify resolution notes.
- [ ] Visitors: check in and check out a test visitor.
- [ ] Leave: submit a test request and approve/reject it.
- [ ] CSV: export a filtered table and report; open in a spreadsheet and verify commas, quotes, Unicode and formula-like values are handled safely.

## 4. Database failure handling

- [ ] With the app closed, temporarily point the test config to an unavailable port or stop MySQL in a controlled test environment.
- [ ] Launch and use connection diagnostics; verify a readable error appears and the app remains usable.
- [ ] Restore the correct config/service immediately and retest the connection.
- [ ] Verify missing optional tables/columns produce a visible error instead of silently displaying misleading data.

## 5. Security and production-readiness gaps

- [ ] The current application does not yet enforce login or role-based permissions.
- [ ] The payment audit table foundation is not yet written by the application.
- [ ] Payment status changes currently lack an enforced immutable audit trail.
- [ ] Backups, restore procedure, credentials protection, and access permissions must be reviewed before real use.

## Acceptance record

Record build result, commit/ZIP name, Qt kit, MySQL version, schema preflight result, each module's pass/fail, and any error text. Do not mark a section passed until it has actually been run on the target machine.

**Current known status:** ZIP structure/integrity can be checked here, but this environment has not compiled the Windows Qt/MSVC/MySQL Connector build or tested it against the user's live database.

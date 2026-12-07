# Upgrade 9 — Final Build, Testing, and Release Handover

This upgrade carries forward the previous project files and adds a structured release checklist, environment capture template, and handover notes.

## Honest status
Packaging this ZIP verifies only that the archive can be read. It does not establish that the project compiles on your PC, connects to your local MySQL server, or passes functional tests. No credentials are included. Complete the checklist below in your configured Windows/Qt environment.

## Recommended order
1. Extract to a new folder and keep a copy of the current working project.
2. Confirm Qt kit, compiler, CMake, Connector/C++ and paths match the current CMake configuration.
3. Configure and build from a clean build directory; save the full configure/build logs.
4. Launch the executable and test connection using your local configuration file without sharing it.
5. Run CRUD workflows with test records only.
6. Verify fees/payments, audit integration, reports/exports, and backup/restore. Mark a feature as implemented only after the source is wired in and its test passes.
7. Check warnings, runtime errors, missing DLLs, and clean shutdown.
8. Package the release with setup notes, known limitations, and a version identifier.

## Release gate
Do not call the application production-ready until critical build/runtime/database/security tests pass, payment totals reconcile, backups have been restored successfully in a separate test schema, and access control is enforced by the application/backend rather than documentation alone.

# Release handover notes

## Deliverables to prepare
- Versioned source ZIP.
- Setup/build instructions and dependency versions.
- Database setup/migration notes that are additive and reviewed.
- Example configuration file with placeholders only.
- Test checklist with actual results and evidence.
- Known limitations and recovery procedure.
- Backup/restore verification evidence.
- Contact/ownership details appropriate to the project.

## Before sharing
- Exclude `database.ini`, `.env`, passwords, tokens, dumps containing real personal data, local build output, and machine-specific secrets.
- Scan the ZIP contents for credentials and local absolute paths.
- Keep a separate private copy of any operational database backup.
- Do not describe checklist templates as passed tests.
- Include only features that are implemented and verified in the release notes.

## Suggested release note format
Version:
Build date:
Qt/compiler/CMake versions:
Database and connector versions:
Build status:
Functional test status:
Known limitations:
Backup/restore status:
Security review status:
Reviewer:

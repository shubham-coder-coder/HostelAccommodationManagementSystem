# Area 1 Security Audit — v12

## Scope of this increment

This increment expands the database-independent authorization regression test matrix in `tests/authorization_and_academic_tests.cpp`. It checks the permission helpers on the shared `Session` object for unauthenticated, Student, Warden, and Admin states. The tests cover the positive and negative sides of permissions for student/room/allocation workflows, payments, complaints, leave, visitors, reports, user management, and database backup/restore.

## Expected permission matrix

| Capability | Unauthenticated | Student | Warden | Admin |
|---|---:|---:|---:|---:|
| Manage students / rooms / allocations | Deny | Deny | Allow | Allow |
| Record payments | Deny | Deny | Allow | Allow |
| Review complaints / leave | Deny | Deny | Allow | Allow |
| Manage visitors | Deny | Deny | Allow | Allow |
| View reports | Deny | Deny | Allow | Allow |
| Manage application users | Deny | Deny | Deny | Allow |
| Backup / restore database | Deny | Deny | Deny | Allow |

## Manual checks still required

1. Build and run `authorization_academic_tests` with the project's configured Qt kit.
2. Sign in as each role and verify the UI controls match the matrix.
3. While signed in, deactivate the account in the database and confirm privileged UI operations fail closed.
4. Change a user's role in the database and confirm existing privileged UI actions are denied until re-authentication.
5. Disconnect MySQL while attempting a guarded action and confirm the action is blocked.
6. Continue auditing direct SQL mutations in `StarterWindow.cpp`; UI checks must not be treated as a replacement for service-layer authorization.

## Verification status

The source/test changes are packaged. Build and runtime tests were not executed in this environment, so the updated test target is not claimed as passing. Area 1 remains in progress until the remaining UI/database paths are audited and the test matrix is executed on the target Qt/MySQL setup.

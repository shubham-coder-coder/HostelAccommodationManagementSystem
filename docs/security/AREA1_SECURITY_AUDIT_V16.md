# Area 1 Security Audit — v16

## Scope of this increment

Expanded the non-database authorization regression test to assert the complete permission-helper matrix for the three supported roles. This is a test-only strengthening of the role matrix; it does not claim that every UI action or service method has been audited or that tests have been executed.

## Expected permission matrix

| Capability | Unauthenticated | Student | Warden | Admin |
|---|---:|---:|---:|---:|
| Manage students | Deny | Deny | Allow | Allow |
| Manage rooms | Deny | Deny | Allow | Allow |
| Allocate rooms | Deny | Deny | Allow | Allow |
| Record payments | Deny | Deny | Allow | Allow |
| Review complaints | Deny | Deny | Allow | Allow |
| Review leave | Deny | Deny | Allow | Allow |
| Manage visitors | Deny | Deny | Allow | Allow |
| View reports | Deny | Deny | Allow | Allow |
| Manage users | Deny | Deny | Deny | Allow |
| Backup/restore | Deny | Deny | Deny | Allow |

## Manual verification

1. Build and run the `authorization_and_academic_tests` target in the configured Qt kit.
2. Confirm the test process exits with code 0 and each role assertion passes.
3. In the application, test the same role matrix through UI controls and direct service entry points; hiding a control is not sufficient authorization.
4. Disable a signed-in account or change its role in another session, then verify sensitive actions are denied until the account is revalidated.
5. Verify students can only access records linked to their own account, including payments, attendance, complaints, and leave requests.

## Limitations / remaining work

- The test added here validates `Session` permission helpers only; it does not prove all service methods enforce them.
- Database-backed tests, integration tests, and application runtime tests were not run for this package.
- Continue the service-by-service authorization audit and wire account revalidation into sensitive service operations before declaring Area 1 complete.

# Area 1 Security Audit — v14

## Changes in this increment

- Allocation, room-vacating, and room-transfer SQL exceptions now return a generic user-facing error rather than exposing connector/SQL exception text.
- Dashboard statistics failures no longer return database driver diagnostics or error codes to the UI.
- These changes reduce disclosure of database internals in application error messages.

## Manual verification

1. Sign in as an Admin or Warden and perform a valid room allocation, vacate, and transfer. Confirm successful workflows still show their normal result.
2. In a test environment only, temporarily make the allocation database operation fail (for example, use a test schema with a required table unavailable). Confirm the UI receives the generic allocation error and no SQL text, table name, server path, or driver code.
3. In a test environment only, make one dashboard query fail. Confirm the UI receives the generic dashboard availability message without database details.
4. Restore the test schema and verify the workflows recover.

## Remaining Area 1 work

- Audit repository-level error propagation and legacy UI paths for database diagnostics.
- Ensure session revalidation is consistently enforced at service boundaries, not only UI guard paths.
- Run authorization and workflow tests in the configured Qt/MSVC environment. Build/runtime tests were not run for this package.

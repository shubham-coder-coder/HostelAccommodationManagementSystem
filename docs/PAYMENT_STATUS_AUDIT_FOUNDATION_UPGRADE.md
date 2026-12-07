# Payment status audit foundation

Adds `database/payment_status_audit_foundation_additive.sql`, which creates an optional audit table for payment status changes. It does not alter payment records, install triggers, or assume the existing `payments.payment_id` and user IDs have matching key types.

**Not yet integrated:** the current status-update action does not write audit rows. Do not claim a complete audit trail until status updates and audit inserts are implemented atomically in one database transaction and the acting authenticated user is known.

## Safe verification

1. Back up the development database.
2. Review the target database name in the SQL.
3. Verify the actual `payments.payment_id` type and the eventual application-user key type.
4. Apply the script only if the table does not already exist and the schema is appropriate.
5. Check that the new table exists; confirm existing payment rows were not changed.
6. Do not manually insert fabricated audit events.

Compilation and live MySQL tests have not been performed.

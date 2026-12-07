# Upgrade 6 — Payment Audit Trail

This package carries forward the integrated project and adds an additive payment audit table, a mutation checklist, and test cases.

## Implementation status
The table foundation is included, but an audit trail is **not active merely because the table exists**. The Qt application must write an audit event for every relevant payment mutation, ideally within the same MySQL transaction as the mutation. This package does not claim those source-code integration changes have been compiled or verified.

## Events to record
- Payment created.
- Payment status changed.
- Amount/reference corrected.
- Refund or void.
- Administrative correction.

Every event should record the actor, payment ID, event type, old/new values when applicable, timestamp, and a non-empty reason for sensitive changes. Do not store passwords, database credentials, card details, or other secrets in the audit log.

## Transaction pattern
1. Start a transaction.
2. Read the current payment row and validate allowed state transition and actor permission.
3. Update the payment row.
4. Insert the audit row with old/new values and reason.
5. Commit only if both update and audit insert succeed; otherwise roll back both.

Use prepared statements. A missing actor/session or missing reason for a sensitive change should deny the operation. Restrict direct UPDATE/DELETE privileges where practical and provide read-only audit access to ordinary staff.

## Safe setup
1. Back up the database and use a test database.
2. Review `database/payment_audit_trail_additive.sql`.
3. Run it only after selecting the intended test schema.
4. Inspect the resulting table.
5. Integrate every payment mutation path and test atomic rollback before using the log as an operational control.

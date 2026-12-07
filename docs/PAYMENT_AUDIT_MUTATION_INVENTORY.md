# Payment mutation inventory

Before calling the audit trail complete, find every path that can change payment data:

- Add payment.
- Change payment status.
- Change amount, payment date, method, or reference.
- Refund, void, or delete payment.
- Any admin correction or import.
- Any background task, utility script, or SQL maintenance operation.

For each path, confirm:
- The authenticated actor and authorization are checked in the operation layer.
- Old values are read from the database, not trusted from the UI.
- The reason is captured for sensitive changes.
- The payment update and audit insert use one transaction.
- Failures roll back both operations.
- Audit rows are not editable through normal UI workflows.

If an operation can modify payment data without producing an audit record, the audit trail is incomplete.

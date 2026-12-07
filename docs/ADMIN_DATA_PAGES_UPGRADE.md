# Admin data pages and workflows

The admin window exposes searchable, read-only tables for payments, complaints, visitors currently inside, leave requests, and room occupancy/fee reporting. Each table can refresh and export its currently visible rows to UTF-8 CSV. CSV fields are quoted and formula-like values are prefixed to reduce spreadsheet formula injection risk.

The workflow buttons use the existing service layer (which enforces role permissions):

- **Payments:** record a completed payment with student ID, positive amount, payment method, payment type, and optional transaction reference.
- **Complaints:** update a selected complaint to Submitted, In Progress, Resolved, or Rejected and add a staff/resolution note.
- **Visitors:** register a visitor against a student and record an exit for the selected visitor entry.
- **Leave requests:** approve or reject a selected request with an optional review comment.

These dialogs validate required fields locally and rely on service/repository validation for final checks. They do not perform schema migrations. Existing database schema compatibility must be verified against the user's database before production use. Database operations currently run synchronously on the UI thread; background workers remain a future improvement.

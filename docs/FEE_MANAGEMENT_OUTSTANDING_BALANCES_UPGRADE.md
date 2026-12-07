# Upgrade 4 — Fee Management and Outstanding Balances

This upgrade carries forward the complete project and adds a safe, additive fee-ledger foundation and implementation/test specification.

## Important status
The files in this upgrade are **not proof that the fee ledger is wired into the Qt GUI or verified against your live database**. Existing payment screens and receipt export are carried forward. The SQL below creates a separate ledger table and does not alter or drop existing tables. Before using it for real fees, inspect the current schema and take a backup.

## Fee calculation rules
For each student and fee period:

- `amount_due` is the agreed charge for that period.
- `amount_paid` is the sum of payments explicitly allocated to that period, not every payment ever made by the student.
- `balance = max(amount_due - amount_paid, 0)`.
- `overpayment = max(amount_paid - amount_due, 0)` and must remain visible rather than being silently discarded.
- A period is `PAID` when balance is zero and amount due is greater than zero; `PARTIAL` when paid amount is greater than zero but balance remains; `UNPAID` when no amount has been allocated; and `OVERPAID` when allocated payments exceed the charge. A separate `OVERDUE` indicator should depend on due date and balance.
- Refunds and failed/pending payments must not be counted as collected money. Only successful/settled payment records should count, according to the actual payment status semantics in the installed schema.
- Do not infer payment allocation from date alone. A payment must be assigned to a fee period, or the user must explicitly allocate it.
- Never change historical fee periods when a room's monthly fee changes; snapshot the agreed amount per period.

## Suggested GUI workflow
1. Select student.
2. Create or review fee period (month, due date, charge).
3. Allocate a completed payment to a period.
4. Recalculate and show amount due, amount paid, balance, and status.
5. Display the student's period-by-period ledger and payment history.
6. Export the currently filtered ledger to CSV.
7. Require confirmation and a reason for corrections/refunds; record an audit event.

## Implementation checklist
- [ ] Confirm exact columns/types in `students`, `rooms`, and `payments`.
- [ ] Decide whether fee amount is based on the room fee snapshot or a manually agreed charge.
- [ ] Add period and payment-allocation DAO methods using prepared statements.
- [ ] Wrap payment insertion/allocation and balance-affecting changes in a transaction.
- [ ] Enforce one fee-period record per student per period.
- [ ] Recalculate totals from source rows; do not trust a user-editable balance field.
- [ ] Exclude PENDING, FAILED, and REFUNDED payments from collected totals.
- [ ] Handle partial payments, overpayments, refunds, and date-boundary cases.
- [ ] Add student-wise ledger, monthly collection, and outstanding reports.
- [ ] Add tests before using real records.

## Safe application steps
1. Back up `hostel_accommodation_db`.
2. Run `database/fee_ledger_foundation_additive.sql` in a **test database first**.
3. Inspect the new table and compare its `student_id` type with the existing `students.student_id`.
4. Do not edit or replace `config/database.ini` with a shared template; it contains credentials.
5. Do not run destructive legacy `schema.sql` scripts against the existing database.

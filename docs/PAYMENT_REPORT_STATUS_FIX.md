# Payment report status compatibility fix

The payment-entry dialog uses `COMPLETED`, `PENDING`, `FAILED`, and `REFUNDED`, while some existing databases may contain `PAID` or `UNPAID`. The report totals now count both `COMPLETED` and `PAID` as completed collections, and both `PENDING` and `UNPAID` as pending amounts. Failed and refunded entries are not counted in either subtotal.

No schema migration is performed. This is a status-category subtotal, not a full fee ledger: authoritative outstanding balances still require an agreed fee schedule, billing period, and refund policy.

## Manual verification
1. Record one payment with status `COMPLETED` and confirm its amount contributes to completed/paid.
2. If legacy rows exist, confirm a `PAID` row is also counted.
3. Confirm `PENDING`/`UNPAID` contribute to pending and `FAILED`/`REFUNDED` do not.
4. Compare displayed amounts against read-only SQL totals on a backed-up test database.

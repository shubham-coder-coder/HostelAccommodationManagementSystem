# Payment reconciliation diagnostics (read-only)

Use this report after selecting the intended schema. It does not write or alter data. It uses the payment columns already queried by the application (`student_id`, `amount`, `status`, `payment_type`, `payment_date`).

```sql
-- Per-student totals by status. Compare against the Payments tab and Reports tab.
SELECT s.student_id, s.full_name, s.usn,
       SUM(CASE WHEN UPPER(p.status) IN ('COMPLETED','PAID')
                THEN p.amount ELSE 0 END) AS paid_total,
       SUM(CASE WHEN UPPER(p.status) IN ('PENDING','UNPAID')
                THEN p.amount ELSE 0 END) AS pending_total,
       SUM(CASE WHEN UPPER(p.status) IN ('FAILED','REFUNDED')
                THEN p.amount ELSE 0 END) AS failed_or_refunded_total
FROM students s
LEFT JOIN payments p ON p.student_id = s.student_id
GROUP BY s.student_id, s.full_name, s.usn
ORDER BY s.full_name, s.student_id;

-- Collection by payment type and calendar month. Failed/refunded transactions are
-- reported separately and are not included in collected_total.
SELECT DATE_FORMAT(p.payment_date, '%Y-%m') AS payment_month,
       p.payment_type,
       SUM(CASE WHEN UPPER(p.status) IN ('COMPLETED','PAID')
                THEN p.amount ELSE 0 END) AS collected_total,
       SUM(CASE WHEN UPPER(p.status) IN ('PENDING','UNPAID')
                THEN p.amount ELSE 0 END) AS pending_total,
       SUM(CASE WHEN UPPER(p.status) IN ('FAILED','REFUNDED')
                THEN p.amount ELSE 0 END) AS failed_or_refunded_total
FROM payments p
GROUP BY DATE_FORMAT(p.payment_date, '%Y-%m'), p.payment_type
ORDER BY payment_month DESC, p.payment_type;
```

## Important limitation
These queries reconcile payment records, but they do **not** calculate the actual outstanding hostel-fee balance because the project schema does not establish a verified fee schedule, billing period, concessions, or invoice ledger. Do not interpret `pending_total` as the amount a student owes. Implementing accurate balances and receipts requires confirmed billing rules and a stable invoice/receipt design.

No live database query or application build was performed for this upgrade.

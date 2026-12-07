-- Read-only payment reconciliation. Run only after selecting the intended schema.
SELECT s.student_id, s.full_name, s.usn,
       SUM(CASE WHEN UPPER(p.status) IN ('COMPLETED','PAID') THEN p.amount ELSE 0 END) AS paid_total,
       SUM(CASE WHEN UPPER(p.status) IN ('PENDING','UNPAID') THEN p.amount ELSE 0 END) AS pending_total,
       SUM(CASE WHEN UPPER(p.status) IN ('FAILED','REFUNDED') THEN p.amount ELSE 0 END) AS failed_or_refunded_total
FROM students s
LEFT JOIN payments p ON p.student_id = s.student_id
GROUP BY s.student_id, s.full_name, s.usn
ORDER BY s.full_name, s.student_id;

SELECT DATE_FORMAT(p.payment_date, '%Y-%m') AS payment_month, p.payment_type,
       SUM(CASE WHEN UPPER(p.status) IN ('COMPLETED','PAID') THEN p.amount ELSE 0 END) AS collected_total,
       SUM(CASE WHEN UPPER(p.status) IN ('PENDING','UNPAID') THEN p.amount ELSE 0 END) AS pending_total,
       SUM(CASE WHEN UPPER(p.status) IN ('FAILED','REFUNDED') THEN p.amount ELSE 0 END) AS failed_or_refunded_total
FROM payments p
GROUP BY DATE_FORMAT(p.payment_date, '%Y-%m'), p.payment_type
ORDER BY payment_month DESC, p.payment_type;

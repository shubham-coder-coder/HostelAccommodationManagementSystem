-- Optional additive audit foundation for payment status changes.
-- Review and run only on a backed-up development database.
USE hostel_accommodation_db;

CREATE TABLE IF NOT EXISTS payment_status_audit (
    audit_id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
    payment_id BIGINT UNSIGNED NOT NULL,
    old_status VARCHAR(40) NULL,
    new_status VARCHAR(40) NOT NULL,
    changed_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    changed_by_user_id BIGINT UNSIGNED NULL,
    change_note VARCHAR(500) NULL,
    PRIMARY KEY (audit_id),
    KEY idx_payment_status_audit_payment (payment_id),
    KEY idx_payment_status_audit_changed_at (changed_at)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;

-- This foundation intentionally does not install triggers or add a foreign key:
-- actual payment/user key types and available privileges must be verified first.
-- Until application code writes audit rows in the same transaction as status
-- changes, this table alone does not provide an enforced audit trail.

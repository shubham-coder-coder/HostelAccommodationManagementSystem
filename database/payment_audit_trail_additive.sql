-- Upgrade 6: additive payment audit trail.
-- Run in a TEST database first after backup. This script does not alter payments.
-- Actor user ID is stored without FK because app_users may not yet be deployed.
-- Integrate writes from the application in the same transaction as the change.

CREATE TABLE IF NOT EXISTS payment_audit_log (
    audit_id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
    payment_id BIGINT UNSIGNED NOT NULL,
    actor_user_id BIGINT UNSIGNED NULL,
    action_type ENUM(
        'CREATED', 'STATUS_CHANGED', 'AMOUNT_CHANGED',
        'REFERENCE_CHANGED', 'REFUNDED', 'VOIDED', 'CORRECTION'
    ) NOT NULL,
    old_status VARCHAR(40) NULL,
    new_status VARCHAR(40) NULL,
    old_amount DECIMAL(12,2) NULL,
    new_amount DECIMAL(12,2) NULL,
    reason VARCHAR(1000) NOT NULL,
    request_id CHAR(36) NULL,
    occurred_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (audit_id),
    KEY idx_payment_audit_payment_time (payment_id, occurred_at),
    KEY idx_payment_audit_actor_time (actor_user_id, occurred_at),
    KEY idx_payment_audit_action_time (action_type, occurred_at)
) ENGINE=InnoDB;

-- This is an empty foundation table. The application must write audit rows.
-- Do not claim an audit trail is active until every relevant mutation path writes
-- to this table atomically and tests confirm rollback behavior.

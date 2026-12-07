-- Upgrade 13: additive audit log for administrative account changes.
-- Run this in the same schema selected by the application.
-- Do not store passwords, password hashes, connection strings, or other secrets here.
CREATE TABLE IF NOT EXISTS app_user_audit_log (
    audit_id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
    actor_user_id BIGINT UNSIGNED NULL,
    actor_username VARCHAR(80) NOT NULL,
    action VARCHAR(40) NOT NULL,
    target_user_id BIGINT UNSIGNED NULL,
    target_username VARCHAR(80) NULL,
    details VARCHAR(500) NOT NULL,
    created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (audit_id),
    KEY idx_app_user_audit_created (created_at),
    KEY idx_app_user_audit_target (target_user_id),
    KEY idx_app_user_audit_actor (actor_user_id)
) ENGINE=InnoDB;

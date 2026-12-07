-- Upgrade 18: Login activity audit. Additive and safe to run more than once.
-- Run against hostel_accommodation_db after the app_users authentication foundation.
CREATE TABLE IF NOT EXISTS app_login_audit (
    audit_id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT PRIMARY KEY,
    attempted_username VARCHAR(80) NOT NULL,
    succeeded BOOLEAN NOT NULL,
    failure_reason VARCHAR(40) NULL,
    attempted_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    INDEX idx_app_login_audit_attempted_at (attempted_at),
    INDEX idx_app_login_audit_username_time (attempted_username, attempted_at)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;

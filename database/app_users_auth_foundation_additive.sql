-- Upgrade 5: additive authentication user-table foundation.
-- Run in a TEST database first. Does not create a default user or password.
-- password_hash stores an encoded PBKDF2-HMAC-SHA256 hash created by the integrated
-- Qt login dialog (random 16-byte salt, 310000 iterations, 32-byte derived key).
-- Never store plaintext passwords. Do not manually insert accounts with guessed hashes.
-- No foreign keys to other tables are required for this foundation.

CREATE TABLE IF NOT EXISTS app_users (
    user_id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
    username VARCHAR(80) NOT NULL,
    password_hash VARCHAR(255) NOT NULL,
    role ENUM('ADMIN', 'STAFF') NOT NULL DEFAULT 'STAFF',
    is_active BOOLEAN NOT NULL DEFAULT TRUE,
    failed_login_count INT UNSIGNED NOT NULL DEFAULT 0,
    locked_until DATETIME NULL,
    mfa_enabled BOOLEAN NOT NULL DEFAULT FALSE,
    mfa_secret VARCHAR(64) NULL,
    password_changed_at DATETIME NULL,
    created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    updated_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP
        ON UPDATE CURRENT_TIMESTAMP,
    PRIMARY KEY (user_id),
    UNIQUE KEY uq_app_users_username (username),
    KEY idx_app_users_active_role (is_active, role)
) ENGINE=InnoDB;

-- No credentials are inserted by this script.

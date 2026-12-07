-- Additive migration: SMTP Settings and Email Notification Audit Logs
-- Safe and non-destructive.

CREATE TABLE IF NOT EXISTS smtp_settings (
    setting_id INT UNSIGNED NOT NULL AUTO_INCREMENT,
    smtp_host VARCHAR(120) NOT NULL DEFAULT 'smtp.gmail.com',
    smtp_port INT UNSIGNED NOT NULL DEFAULT 587,
    smtp_username VARCHAR(120) NOT NULL DEFAULT '',
    smtp_password VARCHAR(255) NOT NULL DEFAULT '',
    from_email VARCHAR(120) NOT NULL DEFAULT 'hostel-admin@institution.edu',
    from_name VARCHAR(120) NOT NULL DEFAULT 'Hostel Administration',
    use_tls BOOLEAN NOT NULL DEFAULT TRUE,
    use_ssl BOOLEAN NOT NULL DEFAULT FALSE,
    is_active BOOLEAN NOT NULL DEFAULT TRUE,
    updated_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
    PRIMARY KEY (setting_id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

CREATE TABLE IF NOT EXISTS email_notifications_log (
    log_id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
    recipient_email VARCHAR(120) NOT NULL,
    recipient_name VARCHAR(120) NULL,
    subject VARCHAR(255) NOT NULL,
    body_text TEXT NOT NULL,
    event_type VARCHAR(50) NOT NULL,
    status ENUM('SENT', 'QUEUED', 'FAILED') NOT NULL DEFAULT 'SENT',
    error_message VARCHAR(500) NULL,
    sent_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (log_id),
    INDEX idx_email_recipient (recipient_email),
    INDEX idx_email_event (event_type),
    INDEX idx_email_sent_at (sent_at)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

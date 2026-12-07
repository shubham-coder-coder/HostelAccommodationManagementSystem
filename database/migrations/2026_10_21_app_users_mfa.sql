-- Add TOTP multi-factor authentication to existing app_users tables.
-- Safe to run more than once on MySQL 8.0.
USE hostel_accommodation_db;

SET @has_mfa_enabled = (
    SELECT COUNT(*) FROM information_schema.columns
    WHERE table_schema = DATABASE() AND table_name = 'app_users' AND column_name = 'mfa_enabled'
);
SET @mfa_enabled_ddl = IF(@has_mfa_enabled = 0,
    'ALTER TABLE app_users ADD COLUMN mfa_enabled BOOLEAN NOT NULL DEFAULT FALSE',
    'SELECT 1');
PREPARE mfa_enabled_stmt FROM @mfa_enabled_ddl;
EXECUTE mfa_enabled_stmt;
DEALLOCATE PREPARE mfa_enabled_stmt;

SET @has_mfa_secret = (
    SELECT COUNT(*) FROM information_schema.columns
    WHERE table_schema = DATABASE() AND table_name = 'app_users' AND column_name = 'mfa_secret'
);
SET @mfa_secret_ddl = IF(@has_mfa_secret = 0,
    'ALTER TABLE app_users ADD COLUMN mfa_secret VARCHAR(64) NULL',
    'SELECT 1');
PREPARE mfa_secret_stmt FROM @mfa_secret_ddl;
EXECUTE mfa_secret_stmt;
DEALLOCATE PREPARE mfa_secret_stmt;

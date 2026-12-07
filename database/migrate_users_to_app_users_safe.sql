-- ============================================================================
-- Safe Non-Destructive Migration: users -> app_users Reconciliation
-- ============================================================================
-- This script safely bridges the legacy `users` table and the active `app_users` table.
-- It is NON-DESTRUCTIVE:
--   1. It does NOT DROP or ALTER the `users` table.
--   2. It preserves all existing foreign keys (e.g. students.user_id -> users.user_id).
--   3. It creates `app_users` and audit tables if they do not yet exist.
--   4. It safely migrates ADMIN and WARDEN accounts from `users` into `app_users`
--      using INSERT IGNORE to prevent duplicate username collisions.
--   5. Existing PBKDF2 password hashes and active status flags are preserved intact.
--
-- Safe to execute against live or development MySQL 8.0+ databases.
-- ============================================================================

USE hostel_accommodation_db;

-- Step 1: Ensure active app_users table exists
CREATE TABLE IF NOT EXISTS app_users (
    user_id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
    username VARCHAR(80) NOT NULL,
    password_hash VARCHAR(255) NOT NULL,
    role ENUM('ADMIN', 'STAFF') NOT NULL DEFAULT 'STAFF',
    is_active BOOLEAN NOT NULL DEFAULT TRUE,
    failed_login_count INT UNSIGNED NOT NULL DEFAULT 0,
    locked_until DATETIME NULL,
    password_changed_at DATETIME NULL,
    created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    updated_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
    PRIMARY KEY (user_id),
    UNIQUE KEY uq_app_users_username (username),
    KEY idx_app_users_active_role (is_active, role)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;

-- Step 2: Ensure security audit tables exist
CREATE TABLE IF NOT EXISTS app_login_audit (
    audit_id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
    attempted_username VARCHAR(80) NOT NULL,
    succeeded BOOLEAN NOT NULL,
    failure_reason VARCHAR(40) NULL,
    attempted_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (audit_id),
    INDEX idx_app_login_audit_attempted_at (attempted_at),
    INDEX idx_app_login_audit_username_time (attempted_username, attempted_at)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;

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
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;

-- Step 3: Safely copy administrative and staff accounts from `users` to `app_users`
-- (Only executes if `users` table exists; ignores duplicate usernames)
SET @users_table_exists = (
    SELECT COUNT(*) 
    FROM information_schema.tables 
    WHERE table_schema = DATABASE() AND table_name = 'users'
);

SET @migrate_sql = IF(@users_table_exists > 0,
    'INSERT IGNORE INTO app_users (username, password_hash, role, is_active, created_at, updated_at) '
    'SELECT username, password_hash, '
    '  CASE WHEN role = ''ADMIN'' THEN ''ADMIN'' ELSE ''STAFF'' END AS role, '
    '  is_active, created_at, updated_at '
    'FROM users '
    'WHERE role IN (''ADMIN'', ''WARDEN'')',
    'DO 0'
);

PREPARE stmt FROM @migrate_sql;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;

-- Step 4: Record migration entry in audit log
INSERT INTO app_user_audit_log (actor_user_id, actor_username, action, target_user_id, target_username, details)
VALUES (NULL, 'SYSTEM_MIGRATION', 'ACCOUNT_MIGRATION', NULL, NULL, 'Safe migration script executed: reconciled users into app_users.');

-- Step 5: Verification check (Read-only output)
SELECT 'app_users account count' AS metric, COUNT(*) AS count FROM app_users
UNION ALL
SELECT 'active admin accounts', COUNT(*) FROM app_users WHERE role = 'ADMIN' AND is_active = TRUE
UNION ALL
SELECT 'active staff accounts', COUNT(*) FROM app_users WHERE role = 'STAFF' AND is_active = TRUE;

-- Select the application's existing schema in Workbench before running this script.
-- Requires the existing student-to-app-user linkage migration.
SET @review_ddl = IF(EXISTS(
    SELECT 1 FROM information_schema.columns WHERE table_schema = DATABASE()
    AND table_name = 'app_users' AND column_name = 'recovery_hash'
), 'SELECT 1', 'ALTER TABLE app_users ADD COLUMN recovery_hash CHAR(64) NULL');
PREPARE review_stmt FROM @review_ddl;
EXECUTE review_stmt;
DEALLOCATE PREPARE review_stmt;

CREATE OR REPLACE SQL SECURITY INVOKER VIEW active_students AS
SELECT s.* FROM students AS s
LEFT JOIN app_users AS u ON u.user_id = s.app_user_id
WHERE s.status = 'ACTIVE' AND (s.app_user_id IS NULL OR u.is_active = TRUE);

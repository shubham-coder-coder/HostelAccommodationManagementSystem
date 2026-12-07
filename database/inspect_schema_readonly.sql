-- READ-ONLY diagnostics. Run in MySQL Workbench after selecting the intended
-- database. These queries do not create, alter, update, or delete any records.
SELECT DATABASE() AS selected_database, VERSION() AS mysql_version;

SELECT TABLE_NAME
FROM information_schema.TABLES
WHERE TABLE_SCHEMA = DATABASE()
ORDER BY TABLE_NAME;

SELECT TABLE_NAME, COLUMN_NAME, COLUMN_TYPE, IS_NULLABLE, COLUMN_KEY, EXTRA
FROM information_schema.COLUMNS
WHERE TABLE_SCHEMA = DATABASE()
  AND TABLE_NAME IN (
    'app_users', 'users', 'app_login_audit', 'app_user_audit_log',
    'students', 'rooms', 'allocations', 'payments', 'payment_audit_log',
    'complaints', 'visitors', 'visitor_entries', 'leave_requests',
    'attendance_records', 'academic_records', 'smtp_settings', 'email_notifications_log'
  )
ORDER BY TABLE_NAME, ORDINAL_POSITION;

SELECT TABLE_NAME, CONSTRAINT_NAME, COLUMN_NAME, REFERENCED_TABLE_NAME,
       REFERENCED_COLUMN_NAME
FROM information_schema.KEY_COLUMN_USAGE
WHERE TABLE_SCHEMA = DATABASE()
  AND REFERENCED_TABLE_NAME IS NOT NULL
  AND TABLE_NAME IN (
    'app_users', 'users', 'app_user_audit_log',
    'allocations', 'payments', 'payment_audit_log',
    'complaints', 'visitor_entries', 'leave_requests',
    'attendance_records', 'academic_records'
  )
ORDER BY TABLE_NAME, CONSTRAINT_NAME, ORDINAL_POSITION;

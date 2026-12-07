-- Read-only database preflight for Hostel Accommodation Management System.
-- Select the intended schema in your SQL client before running this script.
-- This script only reads metadata and sample row counts; it does not change data.
SELECT DATABASE() AS selected_database;

SELECT table_name
FROM information_schema.tables
WHERE table_schema = DATABASE()
  AND table_name IN (
    'students', 'rooms', 'allocations', 'payments',
    'complaints', 'visitors', 'leave_requests'
  )
ORDER BY table_name;

SELECT table_name, column_name, column_type, is_nullable, column_key, extra
FROM information_schema.columns
WHERE table_schema = DATABASE()
  AND table_name IN (
    'students', 'rooms', 'allocations', 'payments',
    'complaints', 'visitors', 'leave_requests'
  )
ORDER BY table_name, ordinal_position;

SELECT table_name, constraint_name, constraint_type
FROM information_schema.table_constraints
WHERE table_schema = DATABASE()
  AND table_name IN (
    'students', 'rooms', 'allocations', 'payments',
    'complaints', 'visitors', 'leave_requests'
  )
ORDER BY table_name, constraint_type, constraint_name;

-- Row counts are dynamic SQL-free, individual safe SELECTs.
SELECT 'students' AS table_name, COUNT(*) AS row_count FROM students;
SELECT 'rooms' AS table_name, COUNT(*) AS row_count FROM rooms;
SELECT 'allocations' AS table_name, COUNT(*) AS row_count FROM allocations;
SELECT 'payments' AS table_name, COUNT(*) AS row_count FROM payments;
SELECT 'complaints' AS table_name, COUNT(*) AS row_count FROM complaints;
SELECT 'visitors' AS table_name, COUNT(*) AS row_count FROM visitors;
SELECT 'leave_requests' AS table_name, COUNT(*) AS row_count FROM leave_requests;

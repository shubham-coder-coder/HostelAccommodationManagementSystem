-- Targeted repair for hostel_accommodation_db.allocations
-- Preserves orphaned allocation rows in a backup table before removing them
-- from the live table, because MySQL cannot enforce foreign keys on orphan rows.
-- Does not drop or recreate users, students, rooms, or allocations.

USE hostel_accommodation_db;

-- Check and report rows whose references have no matching parent.
SELECT 'missing_student' AS issue, a.allocation_id, a.student_id AS missing_reference
FROM allocations a
LEFT JOIN students s ON s.student_id = a.student_id
WHERE s.student_id IS NULL
UNION ALL
SELECT 'missing_room', a.allocation_id, a.room_id
FROM allocations a
LEFT JOIN rooms r ON r.room_id = a.room_id
WHERE r.room_id IS NULL
UNION ALL
SELECT 'missing_user', a.allocation_id, a.allocated_by_user_id
FROM allocations a
LEFT JOIN users u ON u.user_id = a.allocated_by_user_id
WHERE a.allocated_by_user_id IS NOT NULL AND u.user_id IS NULL;

-- Preserve any rows that cannot satisfy a foreign key in a separate table.
CREATE TABLE IF NOT EXISTS allocations_fk_repair_backup LIKE allocations;

INSERT IGNORE INTO allocations_fk_repair_backup
    (allocation_id, student_id, room_id, allocation_date, vacated_date, status,
     allocated_by_user_id, notes, created_at)
SELECT a.allocation_id, a.student_id, a.room_id, a.allocation_date, a.vacated_date,
       a.status, a.allocated_by_user_id, a.notes, a.created_at
FROM allocations a
LEFT JOIN students s ON s.student_id = a.student_id
LEFT JOIN rooms r ON r.room_id = a.room_id
LEFT JOIN users u ON u.user_id = a.allocated_by_user_id
WHERE s.student_id IS NULL
   OR r.room_id IS NULL
   OR (a.allocated_by_user_id IS NOT NULL AND u.user_id IS NULL);

-- Remove only rows with missing parent records, after preserving them above.
DELETE a
FROM allocations a
LEFT JOIN students s ON s.student_id = a.student_id
LEFT JOIN rooms r ON r.room_id = a.room_id
LEFT JOIN users u ON u.user_id = a.allocated_by_user_id
WHERE s.student_id IS NULL
   OR r.room_id IS NULL
   OR (a.allocated_by_user_id IS NOT NULL AND u.user_id IS NULL);

-- Add each relationship only if it is not already present.
SET @sql = IF(
  EXISTS (SELECT 1 FROM INFORMATION_SCHEMA.KEY_COLUMN_USAGE
          WHERE CONSTRAINT_SCHEMA = DATABASE() AND TABLE_NAME = 'allocations'
            AND COLUMN_NAME = 'student_id' AND REFERENCED_TABLE_NAME = 'students'
            AND REFERENCED_COLUMN_NAME = 'student_id'),
  'SELECT ''student foreign key already exists'' AS status',
  'ALTER TABLE allocations ADD CONSTRAINT fk_allocations_student_final FOREIGN KEY (student_id) REFERENCES students(student_id) ON UPDATE RESTRICT ON DELETE RESTRICT'
);
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @sql = IF(
  EXISTS (SELECT 1 FROM INFORMATION_SCHEMA.KEY_COLUMN_USAGE
          WHERE CONSTRAINT_SCHEMA = DATABASE() AND TABLE_NAME = 'allocations'
            AND COLUMN_NAME = 'room_id' AND REFERENCED_TABLE_NAME = 'rooms'
            AND REFERENCED_COLUMN_NAME = 'room_id'),
  'SELECT ''room foreign key already exists'' AS status',
  'ALTER TABLE allocations ADD CONSTRAINT fk_allocations_room_final FOREIGN KEY (room_id) REFERENCES rooms(room_id) ON UPDATE CASCADE ON DELETE RESTRICT'
);
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SET @sql = IF(
  EXISTS (SELECT 1 FROM INFORMATION_SCHEMA.KEY_COLUMN_USAGE
          WHERE CONSTRAINT_SCHEMA = DATABASE() AND TABLE_NAME = 'allocations'
            AND COLUMN_NAME = 'allocated_by_user_id' AND REFERENCED_TABLE_NAME = 'users'
            AND REFERENCED_COLUMN_NAME = 'user_id'),
  'SELECT ''user foreign key already exists'' AS status',
  'ALTER TABLE allocations ADD CONSTRAINT fk_allocations_user_final FOREIGN KEY (allocated_by_user_id) REFERENCES users(user_id) ON UPDATE CASCADE ON DELETE SET NULL'
);
PREPARE stmt FROM @sql; EXECUTE stmt; DEALLOCATE PREPARE stmt;

SHOW CREATE TABLE allocations;

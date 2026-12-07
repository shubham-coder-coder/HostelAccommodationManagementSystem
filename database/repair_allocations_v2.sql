-- Hostel Accommodation Management System: safe repair for the missing allocations table
-- Target: MySQL 8.0+
-- Does not drop or modify users, students, or rooms.
-- Safe to rerun: detects existing foreign keys by column/reference, not only by name.

USE hostel_accommodation_db;

-- Create the table without foreign keys first, so each relationship can be checked separately.
CREATE TABLE IF NOT EXISTS allocations (
    allocation_id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
    student_id BIGINT UNSIGNED NOT NULL,
    room_id BIGINT UNSIGNED NOT NULL,
    allocation_date DATE NOT NULL,
    vacated_date DATE NULL,
    status ENUM('ACTIVE', 'VACATED') NOT NULL DEFAULT 'ACTIVE',
    active_student_id BIGINT UNSIGNED GENERATED ALWAYS AS
        (CASE WHEN status = 'ACTIVE' THEN student_id ELSE NULL END) STORED,
    allocated_by_user_id BIGINT UNSIGNED NULL,
    notes VARCHAR(500) NULL,
    created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (allocation_id),
    UNIQUE KEY uq_allocations_one_active_per_student (active_student_id),
    KEY idx_allocations_room_status (room_id, status),
    KEY idx_allocations_student_history (student_id, allocation_date),
    CONSTRAINT chk_allocations_dates
        CHECK (vacated_date IS NULL OR vacated_date >= allocation_date)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;

-- Student -> students(student_id). Skip if that relationship is already present under any name.
SET @ha_fk_sql = IF(
    EXISTS (
        SELECT 1 FROM INFORMATION_SCHEMA.KEY_COLUMN_USAGE
        WHERE CONSTRAINT_SCHEMA = 'hostel_accommodation_db'
          AND TABLE_NAME = 'allocations'
          AND COLUMN_NAME = 'student_id'
          AND REFERENCED_TABLE_NAME = 'students'
          AND REFERENCED_COLUMN_NAME = 'student_id'
    ),
    'SELECT ''Student foreign key already exists; skipped'' AS repair_status',
    'ALTER TABLE hostel_accommodation_db.allocations ADD CONSTRAINT fk_hostel_alloc_student_v2_20261011 FOREIGN KEY (student_id) REFERENCES hostel_accommodation_db.students(student_id) ON UPDATE RESTRICT ON DELETE RESTRICT'
);
PREPARE ha_fk_stmt FROM @ha_fk_sql;
EXECUTE ha_fk_stmt;
DEALLOCATE PREPARE ha_fk_stmt;

-- Room -> rooms(room_id). Skip if that relationship is already present under any name.
SET @ha_fk_sql = IF(
    EXISTS (
        SELECT 1 FROM INFORMATION_SCHEMA.KEY_COLUMN_USAGE
        WHERE CONSTRAINT_SCHEMA = 'hostel_accommodation_db'
          AND TABLE_NAME = 'allocations'
          AND COLUMN_NAME = 'room_id'
          AND REFERENCED_TABLE_NAME = 'rooms'
          AND REFERENCED_COLUMN_NAME = 'room_id'
    ),
    'SELECT ''Room foreign key already exists; skipped'' AS repair_status',
    'ALTER TABLE hostel_accommodation_db.allocations ADD CONSTRAINT fk_hostel_alloc_room_v2_20261011 FOREIGN KEY (room_id) REFERENCES hostel_accommodation_db.rooms(room_id) ON UPDATE CASCADE ON DELETE RESTRICT'
);
PREPARE ha_fk_stmt FROM @ha_fk_sql;
EXECUTE ha_fk_stmt;
DEALLOCATE PREPARE ha_fk_stmt;

-- Allocating user -> users(user_id). Skip if that relationship is already present under any name.
SET @ha_fk_sql = IF(
    EXISTS (
        SELECT 1 FROM INFORMATION_SCHEMA.KEY_COLUMN_USAGE
        WHERE CONSTRAINT_SCHEMA = 'hostel_accommodation_db'
          AND TABLE_NAME = 'allocations'
          AND COLUMN_NAME = 'allocated_by_user_id'
          AND REFERENCED_TABLE_NAME = 'users'
          AND REFERENCED_COLUMN_NAME = 'user_id'
    ),
    'SELECT ''User foreign key already exists; skipped'' AS repair_status',
    'ALTER TABLE hostel_accommodation_db.allocations ADD CONSTRAINT fk_hostel_alloc_user_v2_20261011 FOREIGN KEY (allocated_by_user_id) REFERENCES hostel_accommodation_db.users(user_id) ON UPDATE CASCADE ON DELETE SET NULL'
);
PREPARE ha_fk_stmt FROM @ha_fk_sql;
EXECUTE ha_fk_stmt;
DEALLOCATE PREPARE ha_fk_stmt;

-- Final verification: this should show the three allocations relationships.
SELECT TABLE_NAME, CONSTRAINT_NAME, COLUMN_NAME,
       REFERENCED_TABLE_NAME, REFERENCED_COLUMN_NAME
FROM INFORMATION_SCHEMA.KEY_COLUMN_USAGE
WHERE CONSTRAINT_SCHEMA = 'hostel_accommodation_db'
  AND TABLE_NAME = 'allocations'
  AND REFERENCED_TABLE_NAME IS NOT NULL
ORDER BY COLUMN_NAME;

SHOW CREATE TABLE allocations;

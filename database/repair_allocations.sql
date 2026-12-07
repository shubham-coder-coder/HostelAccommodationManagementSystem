-- Repair script for Hostel Accommodation Management System
-- MySQL 8.0.46
-- Creates the missing allocations table without dropping existing tables.
-- Foreign keys are added separately to isolate the original CREATE TABLE failure.

USE hostel_accommodation_db;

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
    CONSTRAINT uq_allocations_one_active_per_student UNIQUE (active_student_id),
    CONSTRAINT chk_allocations_dates CHECK (vacated_date IS NULL OR vacated_date >= allocation_date),
    INDEX idx_allocations_room_status (room_id, status),
    INDEX idx_allocations_student_history (student_id, allocation_date)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;

-- Add the student foreign key only if it is not already present on allocations.
SET @ha_fk_sql = IF(
    EXISTS (
        SELECT 1 FROM INFORMATION_SCHEMA.KEY_COLUMN_USAGE
        WHERE CONSTRAINT_SCHEMA = 'hostel_accommodation_db'
          AND TABLE_NAME = 'allocations'
          AND CONSTRAINT_NAME = 'fk_hostel_alloc_student_repair'
          AND REFERENCED_TABLE_NAME IS NOT NULL
    ),
    'SELECT ''Student foreign key already exists; skipped'' AS repair_status',
    'ALTER TABLE hostel_accommodation_db.allocations ADD CONSTRAINT fk_hostel_alloc_student_repair FOREIGN KEY (student_id) REFERENCES hostel_accommodation_db.students(student_id) ON UPDATE RESTRICT ON DELETE RESTRICT'
);
PREPARE ha_fk_stmt FROM @ha_fk_sql;
EXECUTE ha_fk_stmt;
DEALLOCATE PREPARE ha_fk_stmt;

-- Add the room foreign key only if it is not already present on allocations.
SET @ha_fk_sql = IF(
    EXISTS (
        SELECT 1 FROM INFORMATION_SCHEMA.KEY_COLUMN_USAGE
        WHERE CONSTRAINT_SCHEMA = 'hostel_accommodation_db'
          AND TABLE_NAME = 'allocations'
          AND CONSTRAINT_NAME = 'fk_hostel_alloc_room_repair'
          AND REFERENCED_TABLE_NAME IS NOT NULL
    ),
    'SELECT ''Room foreign key already exists; skipped'' AS repair_status',
    'ALTER TABLE hostel_accommodation_db.allocations ADD CONSTRAINT fk_hostel_alloc_room_repair FOREIGN KEY (room_id) REFERENCES hostel_accommodation_db.rooms(room_id) ON UPDATE CASCADE ON DELETE RESTRICT'
);
PREPARE ha_fk_stmt FROM @ha_fk_sql;
EXECUTE ha_fk_stmt;
DEALLOCATE PREPARE ha_fk_stmt;

-- Add the user foreign key only if it is not already present on allocations.
SET @ha_fk_sql = IF(
    EXISTS (
        SELECT 1 FROM INFORMATION_SCHEMA.KEY_COLUMN_USAGE
        WHERE CONSTRAINT_SCHEMA = 'hostel_accommodation_db'
          AND TABLE_NAME = 'allocations'
          AND CONSTRAINT_NAME = 'fk_hostel_alloc_user_repair'
          AND REFERENCED_TABLE_NAME IS NOT NULL
    ),
    'SELECT ''User foreign key already exists; skipped'' AS repair_status',
    'ALTER TABLE hostel_accommodation_db.allocations ADD CONSTRAINT fk_hostel_alloc_user_repair FOREIGN KEY (allocated_by_user_id) REFERENCES hostel_accommodation_db.users(user_id) ON UPDATE CASCADE ON DELETE SET NULL'
);
PREPARE ha_fk_stmt FROM @ha_fk_sql;
EXECUTE ha_fk_stmt;
DEALLOCATE PREPARE ha_fk_stmt;

-- Verify that all three relationships exist.
SELECT
    TABLE_NAME,
    CONSTRAINT_NAME,
    COLUMN_NAME,
    REFERENCED_TABLE_NAME,
    REFERENCED_COLUMN_NAME
FROM INFORMATION_SCHEMA.KEY_COLUMN_USAGE
WHERE CONSTRAINT_SCHEMA = 'hostel_accommodation_db'
  AND TABLE_NAME = 'allocations'
  AND REFERENCED_TABLE_NAME IS NOT NULL
ORDER BY CONSTRAINT_NAME;

SHOW CREATE TABLE allocations;

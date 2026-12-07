-- Additive migration: Academic Records, Marks, and Grade Calculations
-- Safe and non-destructive.

CREATE TABLE IF NOT EXISTS academic_records (
    record_id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
    student_id BIGINT UNSIGNED NOT NULL,
    course_code VARCHAR(30) NOT NULL,
    course_name VARCHAR(120) NOT NULL,
    credits DECIMAL(4,1) NOT NULL DEFAULT 3.0,
    marks DECIMAL(5,2) NOT NULL DEFAULT 0.00,
    grade_point DECIMAL(4,2) NOT NULL DEFAULT 0.00,
    letter_grade VARCHAR(5) NOT NULL DEFAULT 'F',
    semester TINYINT UNSIGNED NOT NULL DEFAULT 1,
    academic_year VARCHAR(20) NOT NULL DEFAULT '2026-27',
    recorded_by_user_id BIGINT UNSIGNED NULL,
    recorded_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (record_id),
    CONSTRAINT uq_academic_student_course_sem UNIQUE (student_id, course_code, semester),
    INDEX idx_academic_student_sem (student_id, semester)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

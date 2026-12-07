-- Hostel Accommodation Management System
-- Target: MySQL 8.0.16+ (CHECK constraints are enforced in these versions).
-- Run this file once from MySQL Workbench using a database administrator account.

CREATE DATABASE IF NOT EXISTS hostel_accommodation_db
    CHARACTER SET utf8mb4
    COLLATE utf8mb4_0900_ai_ci;
USE hostel_accommodation_db;

CREATE TABLE IF NOT EXISTS users (
    user_id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
    username VARCHAR(50) NOT NULL,
    email VARCHAR(120) NOT NULL,
    password_hash VARCHAR(255) NOT NULL,
    role ENUM('ADMIN', 'WARDEN', 'STUDENT') NOT NULL,
    is_active BOOLEAN NOT NULL DEFAULT TRUE,
    created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    updated_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
    last_login_at DATETIME NULL,
    PRIMARY KEY (user_id),
    CONSTRAINT uq_users_username UNIQUE (username),
    CONSTRAINT uq_users_email UNIQUE (email),
    INDEX idx_users_role_active (role, is_active)
) ENGINE=InnoDB;

CREATE TABLE IF NOT EXISTS app_users (
    user_id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
    username VARCHAR(80) NOT NULL,
    password_hash VARCHAR(255) NOT NULL,
    role ENUM('ADMIN', 'WARDEN', 'STAFF', 'STUDENT') NOT NULL DEFAULT 'WARDEN',
    is_active BOOLEAN NOT NULL DEFAULT TRUE,
    failed_login_count INT UNSIGNED NOT NULL DEFAULT 0,
    locked_until DATETIME NULL,
    mfa_enabled BOOLEAN NOT NULL DEFAULT FALSE,
    mfa_secret VARCHAR(64) NULL,
    recovery_hash CHAR(64) NULL,
    password_changed_at DATETIME NULL,
    created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    updated_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
    PRIMARY KEY (user_id),
    UNIQUE KEY uq_app_users_username (username),
    KEY idx_app_users_active_role (is_active, role)
) ENGINE=InnoDB;

CREATE TABLE IF NOT EXISTS students (
    student_id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
    user_id BIGINT UNSIGNED NULL,
    app_user_id BIGINT UNSIGNED NULL,
    full_name VARCHAR(120) NOT NULL,
    usn VARCHAR(30) NOT NULL,
    gender ENUM('MALE', 'FEMALE', 'OTHER', 'PREFER_NOT_TO_SAY') NOT NULL DEFAULT 'PREFER_NOT_TO_SAY',
    dietary_preference ENUM('UNSPECIFIED', 'VEGETARIAN', 'NON_VEGETARIAN') NOT NULL DEFAULT 'UNSPECIFIED',
    date_of_birth DATE NULL,
    phone VARCHAR(25) NOT NULL,
    email VARCHAR(120) NULL,
    address VARCHAR(500) NULL,
    department VARCHAR(80) NOT NULL,
    semester TINYINT UNSIGNED NULL,
    academic_year TINYINT UNSIGNED NULL,
    guardian_name VARCHAR(120) NULL,
    guardian_phone VARCHAR(25) NULL,
    admission_date DATE NOT NULL,
    status ENUM('ACTIVE', 'INACTIVE', 'GRADUATED', 'WITHDRAWN') NOT NULL DEFAULT 'ACTIVE',
    created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    updated_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
    PRIMARY KEY (student_id),
    CONSTRAINT uq_students_usn UNIQUE (usn),
    CONSTRAINT uq_students_user UNIQUE (user_id),
    CONSTRAINT uq_students_app_user UNIQUE (app_user_id),
    CONSTRAINT fk_students_user FOREIGN KEY (user_id) REFERENCES users(user_id)
        ON UPDATE CASCADE ON DELETE SET NULL,
    CONSTRAINT fk_students_app_user FOREIGN KEY (app_user_id) REFERENCES app_users(user_id)
        ON UPDATE CASCADE ON DELETE SET NULL,
    INDEX idx_students_name (full_name),
    INDEX idx_students_department_year (department, academic_year),
    INDEX idx_students_status (status)
) ENGINE=InnoDB;

CREATE TABLE IF NOT EXISTS rooms (
    room_id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
    room_number VARCHAR(20) NOT NULL,
    block_name VARCHAR(50) NOT NULL,
    floor SMALLINT NOT NULL DEFAULT 0,
    room_type ENUM('SINGLE', 'DOUBLE', 'TRIPLE', 'FOUR_SHARING') NOT NULL,
    capacity TINYINT UNSIGNED NOT NULL,
    occupied_beds TINYINT UNSIGNED NOT NULL DEFAULT 0,
    monthly_fee DECIMAL(10,2) NOT NULL DEFAULT 0.00,
    status ENUM('AVAILABLE', 'FULL', 'MAINTENANCE') NOT NULL DEFAULT 'AVAILABLE',
    is_active BOOLEAN NOT NULL DEFAULT TRUE,
    notes VARCHAR(500) NULL,
    created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    updated_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
    PRIMARY KEY (room_id),
    CONSTRAINT uq_rooms_block_number UNIQUE (block_name, room_number),
    CONSTRAINT chk_rooms_capacity_positive CHECK (capacity > 0),
    CONSTRAINT chk_rooms_occupancy CHECK (occupied_beds <= capacity),
    CONSTRAINT chk_rooms_fee_nonnegative CHECK (monthly_fee >= 0),
    INDEX idx_rooms_status_type (status, room_type),
    INDEX idx_rooms_block_floor (block_name, floor)
) ENGINE=InnoDB;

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
    CONSTRAINT fk_allocations_student FOREIGN KEY (student_id) REFERENCES students(student_id)
        ON UPDATE RESTRICT ON DELETE RESTRICT,
    CONSTRAINT fk_allocations_room FOREIGN KEY (room_id) REFERENCES rooms(room_id)
        ON UPDATE CASCADE ON DELETE RESTRICT,
    CONSTRAINT fk_allocations_user FOREIGN KEY (allocated_by_user_id) REFERENCES users(user_id)
        ON UPDATE CASCADE ON DELETE SET NULL,
    CONSTRAINT chk_allocations_dates CHECK (vacated_date IS NULL OR vacated_date >= allocation_date),
    INDEX idx_allocations_room_status (room_id, status),
    INDEX idx_allocations_student_history (student_id, allocation_date)
) ENGINE=InnoDB;

-- Fee charges are separate from payments so pending balances can be calculated
-- correctly even when a student pays in instalments or one payment covers several fees.
CREATE TABLE IF NOT EXISTS fee_charges (
    charge_id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
    student_id BIGINT UNSIGNED NOT NULL,
    fee_type ENUM('HOSTEL_FEE', 'MESS_FEE', 'SECURITY_DEPOSIT', 'FINE', 'OTHER') NOT NULL,
    description VARCHAR(255) NOT NULL,
    amount DECIMAL(10,2) NOT NULL,
    due_date DATE NULL,
    charge_date DATE NOT NULL,
    status ENUM('OPEN', 'CANCELLED') NOT NULL DEFAULT 'OPEN',
    created_by_user_id BIGINT UNSIGNED NULL,
    created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (charge_id),
    CONSTRAINT fk_fee_charges_student FOREIGN KEY (student_id) REFERENCES students(student_id)
        ON UPDATE CASCADE ON DELETE RESTRICT,
    CONSTRAINT fk_fee_charges_user FOREIGN KEY (created_by_user_id) REFERENCES users(user_id)
        ON UPDATE CASCADE ON DELETE SET NULL,
    CONSTRAINT chk_fee_charges_amount CHECK (amount > 0),
    INDEX idx_fee_charges_student_due (student_id, due_date, status),
    INDEX idx_fee_charges_type_date (fee_type, charge_date)
) ENGINE=InnoDB;

CREATE TABLE IF NOT EXISTS payments (
    payment_id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
    student_id BIGINT UNSIGNED NOT NULL,
    amount DECIMAL(10,2) NOT NULL,
    payment_date DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    payment_method ENUM('CASH', 'UPI', 'CARD', 'BANK_TRANSFER') NOT NULL,
    transaction_reference VARCHAR(120) NULL,
    payment_type ENUM('HOSTEL_FEE', 'MESS_FEE', 'SECURITY_DEPOSIT', 'FINE', 'OTHER') NOT NULL,
    status ENUM('PENDING', 'COMPLETED', 'FAILED', 'REFUNDED') NOT NULL DEFAULT 'COMPLETED',
    notes VARCHAR(500) NULL,
    recorded_by_user_id BIGINT UNSIGNED NULL,
    created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (payment_id),
    CONSTRAINT fk_payments_student FOREIGN KEY (student_id) REFERENCES students(student_id)
        ON UPDATE CASCADE ON DELETE RESTRICT,
    CONSTRAINT fk_payments_user FOREIGN KEY (recorded_by_user_id) REFERENCES users(user_id)
        ON UPDATE CASCADE ON DELETE SET NULL,
    CONSTRAINT uq_payments_transaction_reference UNIQUE (transaction_reference),
    CONSTRAINT chk_payments_amount CHECK (amount > 0),
    INDEX idx_payments_student_date (student_id, payment_date),
    INDEX idx_payments_status_date (status, payment_date)
) ENGINE=InnoDB;

CREATE TABLE IF NOT EXISTS payment_allocations (
    payment_allocation_id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
    payment_id BIGINT UNSIGNED NOT NULL,
    charge_id BIGINT UNSIGNED NOT NULL,
    amount_applied DECIMAL(10,2) NOT NULL,
    created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (payment_allocation_id),
    CONSTRAINT uq_payment_charge UNIQUE (payment_id, charge_id),
    CONSTRAINT fk_payment_allocations_payment FOREIGN KEY (payment_id) REFERENCES payments(payment_id)
        ON UPDATE CASCADE ON DELETE RESTRICT,
    CONSTRAINT fk_payment_allocations_charge FOREIGN KEY (charge_id) REFERENCES fee_charges(charge_id)
        ON UPDATE CASCADE ON DELETE RESTRICT,
    CONSTRAINT chk_payment_allocations_amount CHECK (amount_applied > 0),
    INDEX idx_payment_allocations_charge (charge_id)
) ENGINE=InnoDB;

CREATE TABLE IF NOT EXISTS complaints (
    complaint_id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
    student_id BIGINT UNSIGNED NOT NULL,
    room_id BIGINT UNSIGNED NULL,
    category ENUM('ELECTRICAL', 'PLUMBING', 'CLEANING', 'FURNITURE', 'INTERNET', 'OTHER') NOT NULL,
    description TEXT NOT NULL,
    complaint_date DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    priority ENUM('LOW', 'MEDIUM', 'HIGH', 'URGENT') NOT NULL DEFAULT 'MEDIUM',
    status ENUM('SUBMITTED', 'IN_PROGRESS', 'RESOLVED', 'REJECTED') NOT NULL DEFAULT 'SUBMITTED',
    resolution_comment TEXT NULL,
    assigned_to_user_id BIGINT UNSIGNED NULL,
    resolved_at DATETIME NULL,
    updated_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
    PRIMARY KEY (complaint_id),
    CONSTRAINT fk_complaints_student FOREIGN KEY (student_id) REFERENCES students(student_id)
        ON UPDATE CASCADE ON DELETE RESTRICT,
    CONSTRAINT fk_complaints_room FOREIGN KEY (room_id) REFERENCES rooms(room_id)
        ON UPDATE CASCADE ON DELETE SET NULL,
    CONSTRAINT fk_complaints_assignee FOREIGN KEY (assigned_to_user_id) REFERENCES users(user_id)
        ON UPDATE CASCADE ON DELETE SET NULL,
    INDEX idx_complaints_status_priority (status, priority),
    INDEX idx_complaints_student_date (student_id, complaint_date)
) ENGINE=InnoDB;

CREATE TABLE IF NOT EXISTS visitors (
    visitor_id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
    visitor_name VARCHAR(120) NOT NULL,
    phone VARCHAR(25) NOT NULL,
    email VARCHAR(120) NULL,
    created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (visitor_id),
    INDEX idx_visitors_name (visitor_name),
    INDEX idx_visitors_phone (phone)
) ENGINE=InnoDB;

CREATE TABLE IF NOT EXISTS visitor_entries (
    visitor_entry_id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
    visitor_id BIGINT UNSIGNED NOT NULL,
    student_id BIGINT UNSIGNED NOT NULL,
    relationship_to_student VARCHAR(60) NOT NULL,
    purpose VARCHAR(255) NOT NULL,
    entry_time DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    exit_time DATETIME NULL,
    visit_date DATE GENERATED ALWAYS AS (DATE(entry_time)) STORED,
    status ENUM('INSIDE', 'EXITED') NOT NULL DEFAULT 'INSIDE',
    recorded_by_user_id BIGINT UNSIGNED NULL,
    notes VARCHAR(500) NULL,
    PRIMARY KEY (visitor_entry_id),
    CONSTRAINT fk_visitor_entries_visitor FOREIGN KEY (visitor_id) REFERENCES visitors(visitor_id)
        ON UPDATE CASCADE ON DELETE RESTRICT,
    CONSTRAINT fk_visitor_entries_student FOREIGN KEY (student_id) REFERENCES students(student_id)
        ON UPDATE CASCADE ON DELETE RESTRICT,
    CONSTRAINT fk_visitor_entries_user FOREIGN KEY (recorded_by_user_id) REFERENCES users(user_id)
        ON UPDATE CASCADE ON DELETE SET NULL,
    CONSTRAINT chk_visitor_entry_exit CHECK (exit_time IS NULL OR exit_time >= entry_time),
    INDEX idx_visitor_entries_status_time (status, entry_time),
    INDEX idx_visitor_entries_date (visit_date)
) ENGINE=InnoDB;

CREATE TABLE IF NOT EXISTS leave_requests (
    leave_id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
    student_id BIGINT UNSIGNED NOT NULL,
    from_date DATE NOT NULL,
    to_date DATE NOT NULL,
    reason TEXT NOT NULL,
    applied_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    status ENUM('PENDING', 'APPROVED', 'REJECTED') NOT NULL DEFAULT 'PENDING',
    approval_comment TEXT NULL,
    reviewed_by_user_id BIGINT UNSIGNED NULL,
    reviewed_at DATETIME NULL,
    created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (leave_id),
    CONSTRAINT fk_leave_requests_student FOREIGN KEY (student_id) REFERENCES students(student_id)
        ON UPDATE CASCADE ON DELETE RESTRICT,
    CONSTRAINT fk_leave_requests_reviewer FOREIGN KEY (reviewed_by_user_id) REFERENCES users(user_id)
        ON UPDATE CASCADE ON DELETE SET NULL,
    CONSTRAINT chk_leave_request_dates CHECK (to_date >= from_date),
    INDEX idx_leave_requests_status_dates (status, from_date, to_date),
    INDEX idx_leave_requests_student (student_id, applied_at)
) ENGINE=InnoDB;

CREATE TABLE IF NOT EXISTS room_transfers (
    transfer_id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
    student_id BIGINT UNSIGNED NOT NULL,
    previous_allocation_id BIGINT UNSIGNED NOT NULL,
    new_allocation_id BIGINT UNSIGNED NOT NULL,
    from_room_id BIGINT UNSIGNED NOT NULL,
    to_room_id BIGINT UNSIGNED NOT NULL,
    transferred_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    remarks VARCHAR(500) NULL,
    processed_by_user_id BIGINT UNSIGNED NULL,
    PRIMARY KEY (transfer_id),
    CONSTRAINT uq_room_transfer_new_allocation UNIQUE (new_allocation_id),
    CONSTRAINT fk_room_transfers_student FOREIGN KEY (student_id) REFERENCES students(student_id)
        ON UPDATE CASCADE ON DELETE RESTRICT,
    CONSTRAINT fk_room_transfers_previous_allocation FOREIGN KEY (previous_allocation_id) REFERENCES allocations(allocation_id)
        ON UPDATE CASCADE ON DELETE RESTRICT,
    CONSTRAINT fk_room_transfers_new_allocation FOREIGN KEY (new_allocation_id) REFERENCES allocations(allocation_id)
        ON UPDATE CASCADE ON DELETE RESTRICT,
    CONSTRAINT fk_room_transfers_from_room FOREIGN KEY (from_room_id) REFERENCES rooms(room_id)
        ON UPDATE CASCADE ON DELETE RESTRICT,
    CONSTRAINT fk_room_transfers_to_room FOREIGN KEY (to_room_id) REFERENCES rooms(room_id)
        ON UPDATE CASCADE ON DELETE RESTRICT,
    CONSTRAINT fk_room_transfers_user FOREIGN KEY (processed_by_user_id) REFERENCES users(user_id)
        ON UPDATE CASCADE ON DELETE SET NULL,
    INDEX idx_room_transfers_student_date (student_id, transferred_at)
) ENGINE=InnoDB;

-- ============================================================================
-- Enterprise Authentication & Security Audit Foundations (HostelOS Pro)
-- ============================================================================

CREATE TABLE IF NOT EXISTS app_login_audit (
    audit_id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
    attempted_username VARCHAR(80) NOT NULL,
    succeeded BOOLEAN NOT NULL,
    failure_reason VARCHAR(40) NULL,
    attempted_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (audit_id),
    INDEX idx_app_login_audit_attempted_at (attempted_at),
    INDEX idx_app_login_audit_username_time (attempted_username, attempted_at)
) ENGINE=InnoDB;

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
) ENGINE=InnoDB;

CREATE TABLE IF NOT EXISTS payment_audit_log (
    audit_id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
    payment_id BIGINT UNSIGNED NOT NULL,
    actor_user_id BIGINT UNSIGNED NULL,
    action_type ENUM(
        'CREATED', 'STATUS_CHANGED', 'AMOUNT_CHANGED',
        'REFERENCE_CHANGED', 'REFUNDED', 'VOIDED', 'CORRECTION'
    ) NOT NULL,
    old_status VARCHAR(40) NULL,
    new_status VARCHAR(40) NULL,
    old_amount DECIMAL(12,2) NULL,
    new_amount DECIMAL(12,2) NULL,
    reason VARCHAR(1000) NOT NULL,
    request_id CHAR(36) NULL,
    occurred_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (audit_id),
    KEY idx_payment_audit_payment_time (payment_id, occurred_at),
    KEY idx_payment_audit_actor_time (actor_user_id, occurred_at),
    KEY idx_payment_audit_action_time (action_type, occurred_at)
) ENGINE=InnoDB;

-- ============================================================================
-- Attendance, Academic Records & Notification Foundations
-- ============================================================================

CREATE TABLE IF NOT EXISTS attendance_records (
    attendance_id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
    student_id BIGINT UNSIGNED NOT NULL,
    attendance_date DATE NOT NULL,
    attendance_status ENUM('PRESENT', 'ABSENT', 'LATE', 'EXCUSED') NOT NULL DEFAULT 'PRESENT',
    recorded_by BIGINT UNSIGNED NULL,
    notes VARCHAR(500) NULL,
    created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    updated_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
    PRIMARY KEY (attendance_id),
    CONSTRAINT uq_attendance_student_date UNIQUE (student_id, attendance_date),
    CONSTRAINT fk_attendance_student FOREIGN KEY (student_id) REFERENCES students(student_id)
        ON UPDATE CASCADE ON DELETE RESTRICT,
    INDEX idx_attendance_date_status (attendance_date, attendance_status),
    INDEX idx_attendance_student_date (student_id, attendance_date)
) ENGINE=InnoDB;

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
    CONSTRAINT fk_academic_student FOREIGN KEY (student_id) REFERENCES students(student_id)
        ON UPDATE CASCADE ON DELETE RESTRICT,
    CONSTRAINT chk_academic_marks CHECK (marks >= 0.0 AND marks <= 100.0),
    CONSTRAINT chk_academic_credits CHECK (credits > 0.0),
    INDEX idx_academic_student_sem (student_id, semester)
) ENGINE=InnoDB;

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
) ENGINE=InnoDB;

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
) ENGINE=InnoDB;


CREATE OR REPLACE SQL SECURITY INVOKER VIEW active_students AS
SELECT s.* FROM students AS s
LEFT JOIN app_users AS u ON u.user_id = s.app_user_id
WHERE s.status = 'ACTIVE' AND (s.app_user_id IS NULL OR u.is_active = TRUE);

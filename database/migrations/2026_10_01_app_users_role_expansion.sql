-- Additive migration: Expand app_users.role ENUM safely to include 'ADMIN', 'WARDEN', 'STAFF', 'STUDENT'
-- Safe to run on MySQL 8.0+; preserves all existing user records.

ALTER TABLE app_users 
    MODIFY COLUMN role ENUM('ADMIN', 'WARDEN', 'STAFF', 'STUDENT') NOT NULL DEFAULT 'WARDEN';

-- DEPRECATED / DO NOT RUN for the current application.
-- This older script conflicts with app_users_auth_foundation_additive.sql
-- (it adds different columns and is_active semantics). Retained for history only.
-- Use database/app_users_auth_foundation_additive.sql after read-only preflight.

-- Authentication groundwork only. This script is additive and does not create
-- a default account or store plaintext passwords. The current application does
-- not yet authenticate against this table.
USE hostel_accommodation_db;

CREATE TABLE IF NOT EXISTS app_users (
    user_id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
    username VARCHAR(80) NOT NULL,
    password_hash VARCHAR(255) NOT NULL,
    password_salt VARCHAR(255) NOT NULL,
    password_algorithm VARCHAR(40) NOT NULL,
    role ENUM('ADMIN', 'STAFF') NOT NULL DEFAULT 'STAFF',
    is_active TINYINT(1) NOT NULL DEFAULT 1,
    created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    updated_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
    PRIMARY KEY (user_id),
    UNIQUE KEY uq_app_users_username (username)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;

-- Deliberately no INSERT: create users only through a future secure account
-- provisioning workflow that computes a vetted password hash and random salt.

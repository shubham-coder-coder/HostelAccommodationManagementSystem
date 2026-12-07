-- Store actual student dietary preferences for the mess dashboard.
-- Safe to run more than once on MySQL 8.0.
USE hostel_accommodation_db;

SET @has_dietary_preference = (
    SELECT COUNT(*) FROM information_schema.columns
    WHERE table_schema = DATABASE()
      AND table_name = 'students'
      AND column_name = 'dietary_preference'
);
SET @dietary_preference_ddl = IF(@has_dietary_preference = 0,
    "ALTER TABLE students ADD COLUMN dietary_preference ENUM('UNSPECIFIED','VEGETARIAN','NON_VEGETARIAN') NOT NULL DEFAULT 'UNSPECIFIED' AFTER gender",
    'SELECT 1');
PREPARE dietary_preference_stmt FROM @dietary_preference_ddl;
EXECUTE dietary_preference_stmt;
DEALLOCATE PREPARE dietary_preference_stmt;

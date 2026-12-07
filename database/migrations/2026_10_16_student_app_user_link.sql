-- Run once after app_users has been created (for example, after
-- app_users_auth_foundation_additive.sql). This keeps the legacy users link
-- intact while adding a separate link to the application's login account.
ALTER TABLE students
    ADD COLUMN app_user_id BIGINT UNSIGNED NULL AFTER user_id,
    ADD CONSTRAINT uq_students_app_user UNIQUE (app_user_id),
    ADD CONSTRAINT fk_students_app_user FOREIGN KEY (app_user_id)
        REFERENCES app_users(user_id)
        ON UPDATE CASCADE ON DELETE SET NULL;

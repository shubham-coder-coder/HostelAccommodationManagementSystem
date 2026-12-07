-- DEMONSTRATION DATA ONLY. Run once, after schema.sql, on a fresh local database.
-- Demo passwords are stored as PBKDF2-SHA256 hashes, not plain text.
USE hostel_accommodation_db;

INSERT INTO users (user_id, username, email, password_hash, role, is_active) VALUES
(1, 'admin', 'admin@hostel.local', 'pbkdf2_sha256$310000$p53eJJqjxjV9qp2S3FQCuA==$HBy2CMFfF5TO0j0tZvrnp6lXbudoSAX5I1VQtoX51vo=', 'ADMIN', TRUE),
(2, 'warden', 'warden@hostel.local', 'pbkdf2_sha256$310000$LZkEN9Akmz4ZEnxsuSCcQQ==$ah7s7nMUuOl1DT9yNL10ONQTT6xM8Q8b/A1J/EiiGS0=', 'WARDEN', TRUE),
(3, 'student', 'student@hostel.local', 'pbkdf2_sha256$310000$J2GMboW5K7fLo3KzIV6pnQ==$XIvXqFoFZRlsiTw2TuIVg/fx1pC9dIr/qJrPd4DpX88=', 'STUDENT', TRUE);

INSERT INTO students
(student_id, user_id, full_name, usn, gender, date_of_birth, phone, email, address,
 department, semester, academic_year, guardian_name, guardian_phone, admission_date, status)
VALUES
(1, 3, 'Ananya Rao', '1NH23CS001', 'FEMALE', '2005-02-14', '9876500001', 'ananya.rao@example.test',
 'Demo address, Hubballi', 'Computer Science and Engineering', 5, 3, 'Suresh Rao', '9876500101', '2024-08-01', 'ACTIVE'),
(2, NULL, 'Ravi Kumar', '1NH23EC014', 'MALE', '2004-11-07', '9876500002', 'ravi.kumar@example.test',
 'Demo address, Dharwad', 'Electronics and Communication Engineering', 5, 3, 'Kiran Kumar', '9876500102', '2024-08-01', 'ACTIVE'),
(3, NULL, 'Meera Shetty', '1NH24CS027', 'FEMALE', '2006-04-21', '9876500003', 'meera.shetty@example.test',
 'Demo address, Belagavi', 'Computer Science and Engineering', 3, 2, 'Ramesh Shetty', '9876500103', '2025-08-01', 'ACTIVE');

INSERT INTO rooms
(room_id, room_number, block_name, floor, room_type, capacity, occupied_beds, monthly_fee, status, is_active, notes)
VALUES
(1, '101', 'A Block', 1, 'DOUBLE', 2, 2, 4500.00, 'FULL', TRUE, 'Demo room at full capacity'),
(2, '102', 'A Block', 1, 'TRIPLE', 3, 1, 3500.00, 'AVAILABLE', TRUE, 'Demo room with two available beds'),
(3, '205', 'B Block', 2, 'FOUR_SHARING', 4, 0, 3000.00, 'MAINTENANCE', TRUE, 'Temporarily closed for maintenance'),
(4, '206', 'B Block', 2, 'SINGLE', 1, 0, 6500.00, 'AVAILABLE', TRUE, 'Demo single room');

INSERT INTO allocations
(allocation_id, student_id, room_id, allocation_date, vacated_date, status, allocated_by_user_id, notes)
VALUES
(1, 1, 1, '2025-08-01', NULL, 'ACTIVE', 2, 'Seeded demonstration allocation'),
(2, 3, 1, '2025-08-02', NULL, 'ACTIVE', 2, 'Seeded demonstration allocation'),
(3, 2, 2, '2025-08-01', NULL, 'ACTIVE', 2, 'Seeded demonstration allocation');

INSERT INTO fee_charges
(charge_id, student_id, fee_type, description, amount, due_date, charge_date, status, created_by_user_id)
VALUES
(1, 1, 'HOSTEL_FEE', 'Hostel fee - October 2026', 4500.00, '2026-10-15', '2026-10-01', 'OPEN', 1),
(2, 1, 'MESS_FEE', 'Mess fee - October 2026', 2200.00, '2026-10-15', '2026-10-01', 'OPEN', 1),
(3, 2, 'HOSTEL_FEE', 'Hostel fee - October 2026', 3500.00, '2026-10-15', '2026-10-01', 'OPEN', 1);

INSERT INTO payments
(payment_id, student_id, amount, payment_date, payment_method, transaction_reference, payment_type, status, notes, recorded_by_user_id)
VALUES
(1, 1, 2000.00, '2026-10-05 10:15:00', 'UPI', 'DEMO-UPI-0001', 'HOSTEL_FEE', 'COMPLETED', 'Demo partial payment', 1),
(2, 2, 3500.00, '2026-10-06 11:30:00', 'CASH', 'DEMO-CASH-0002', 'HOSTEL_FEE', 'COMPLETED', 'Demo full hostel payment', 1);

INSERT INTO payment_allocations (payment_allocation_id, payment_id, charge_id, amount_applied) VALUES
(1, 1, 1, 2000.00),
(2, 2, 3, 3500.00);

INSERT INTO complaints
(complaint_id, student_id, room_id, category, description, complaint_date, priority, status, resolution_comment, assigned_to_user_id)
VALUES
(1, 1, 1, 'INTERNET', 'Wi-Fi signal is weak near the room entrance.', '2026-10-07 09:00:00', 'MEDIUM', 'SUBMITTED', NULL, 2);

INSERT INTO visitors (visitor_id, visitor_name, phone, email) VALUES
(1, 'Suresh Rao', '9876500101', 'suresh.rao@example.test');

INSERT INTO visitor_entries
(visitor_entry_id, visitor_id, student_id, relationship_to_student, purpose, entry_time, exit_time, status, recorded_by_user_id, notes)
VALUES
(1, 1, 1, 'Father', 'Student visit', '2026-10-08 15:00:00', '2026-10-08 16:10:00', 'EXITED', 2, 'Demo visitor history');

INSERT INTO leave_requests
(leave_id, student_id, from_date, to_date, reason, applied_at, status, approval_comment, reviewed_by_user_id, reviewed_at)
VALUES
(1, 1, '2026-10-20', '2026-10-22', 'Family function at home.', '2026-10-09 12:00:00', 'PENDING', NULL, NULL, NULL);

-- Room 101 has two active occupants, room 102 has one, and the other rooms are empty.

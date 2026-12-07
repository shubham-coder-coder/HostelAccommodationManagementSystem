# Database design and relationships

Database: `hostel_management`, InnoDB, UTF-8 (`utf8mb4`). The schema targets MySQL 8.0.16+ so `CHECK` constraints are enforced.

## Entity relationship summary

```text
users 1 ─── 0..1 students
students 1 ─── many allocations ─── 1 rooms
students 1 ─── many fee_charges
students 1 ─── many payments ─── many fee_charges (through payment_allocations)
students 1 ─── many complaints; complaints may reference a room
visitors 1 ─── many visitor_entries ─── 1 students
students 1 ─── many leave_requests
room_transfers ─── student + previous allocation + new allocation + from/to rooms
users ─── audit/reviewer/assignee references for administrative actions
```

## Tables and purpose

- `users`: username, email, password hash, role, active flag, login timestamps.
- `students`: academic, contact, guardian, admission and status details; optional `user_id` enables a student portal account.
- `rooms`: block and room number, floor/type, capacity, occupied beds, fee, status.
- `allocations`: allocation history. `active_student_id` is a generated nullable value that equals `student_id` for ACTIVE rows and NULL for VACATED rows. Its UNIQUE constraint permits at most one active allocation per student while retaining multiple historical allocations.
- `fee_charges`: charges owed by a student. This is needed to calculate dues properly; payment history alone cannot tell how much remains unpaid.
- `payments`: actual payment transactions, methods, status and optional unique reference.
- `payment_allocations`: amount of a completed payment applied to an individual fee charge; supports instalments and payments spanning multiple charges.
- `complaints`: student issue, optional room, priority, workflow status and resolution.
- `visitors`: visitor contact details independent from each visit.
- `visitor_entries`: visit events, host student, purpose, entry/exit time and current inside/exited status.
- `leave_requests`: dates, reason, pending/approved/rejected status and reviewer.
- `room_transfers`: audit record linking the previous and new allocations, rooms, student and processor.

## Integrity rules

- Unique username and email; unique student USN; unique student portal account link.
- Room capacity must be positive and occupied beds must not exceed capacity.
- Room status and `occupied_beds` must remain consistent. Application services update both inside a transaction; never update one without the other.
- An active-allocation unique index prevents allocating the same student twice.
- Student/room history is protected with `ON DELETE RESTRICT`; deactivate records rather than deleting records referenced by history.
- Payments, charges and applied payment amounts must be positive.
- Leave and checkout dates cannot run backwards.
- Transaction references may be NULL, but a non-NULL transaction reference must be unique.
- Use prepared statements for values. SQL identifiers such as sort columns cannot be bound as parameters and must come from a strict allowlist.

## Why `fee_charges` and `payment_allocations` are extra tables

A `payments` table records money received; it does not by itself record every amount the student was billed. `fee_charges` stores what is owed. `payment_allocations` links payments to specific charges, allowing remaining balance = charge amount − applied completed payments, while preserving a clear receipt/payment history.

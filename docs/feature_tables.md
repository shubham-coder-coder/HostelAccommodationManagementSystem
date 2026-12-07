# Expected tables for integrated modules

The desktop app does not auto-create tables or alter the live database. Use this as a compatibility checklist only, not as a migration script.

## Complaints
`complaints`: `complaint_id`, `student_id`, nullable `room_id`, `category`, `description`, `priority`, `status`, nullable `resolution_comment`, nullable `resolved_at`, `complaint_date`. Joins to `students(student_id, full_name, usn)` and optionally `rooms(room_id, block_name, room_number)`.

## Visitors
`visitors`: `visitor_id`, `visitor_name`, `phone`, nullable `email`.
`visitor_entries`: `visitor_entry_id`, `visitor_id`, `student_id`, `relationship_to_student`, `purpose`, `entry_time`, nullable `exit_time`, `status`, nullable `notes`. Joins to students and visitors. Phone is used to find an existing visitor record.

## Leave requests
`leave_requests`: `leave_id`, `student_id`, `from_date`, `to_date`, `reason`, `applied_at`, `status`, nullable `approval_comment`, nullable `reviewed_at`.

## Payments
`payments`: `payment_id`, `student_id`, `amount`, `payment_date`, `payment_method`, nullable `transaction_reference`, `payment_type`, `status`, nullable `notes`.

## Existing-project caution
The supplied historical SQL files contain schema variants and destructive rebuild scripts. Do not run them against an existing database just to make a screen work. First take a backup and inspect the actual table definitions. The UI deliberately surfaces query errors rather than silently changing your database.


## Reports (new upgrade)

| Feature | Behavior | Database impact |
|---|---|---|
| Summary dashboard | Reads student, room occupancy, payment, leave, complaint, and visitor counts/totals | Read-only SELECT queries; no schema changes |
| CSV export | Saves the currently visible report table as a CSV file chosen by the user | Local file only |

The report queries assume the table/column names used by the current UI implementation. If the local database differs, check the error shown in the Reports tab and reconcile against a backup before changing schema.

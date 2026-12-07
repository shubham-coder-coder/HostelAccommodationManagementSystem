# Attendance service implementation

## Included

- `include/models/AttendanceRecord.h`: domain model and strict status mapping (`PRESENT`, `ABSENT`, `LATE`, `EXCUSED`).
- `include/repositories/AttendanceRepository.h` and `src/repositories/AttendanceRepository.cpp`: parameterized SQL for upsert and reads by date/student.
- `include/services/AttendanceService.h` and `src/services/AttendanceService.cpp`: session authorization, date/student validation, future-date rejection, recorder attribution, and notes length cap.
- `database/migrations/2026_10_attendance_records_additive.sql`: additive table with unique `(student_id, attendance_date)` to avoid duplicate daily records.
- CTest regression checks for attendance status serialization/parsing.

## Important boundaries

The service is a backend foundation; no attendance page has been wired into the current UI in this change. The migration deliberately does not guess a foreign-key type for the deployed `students` and user tables. Review schema compatibility and take a verified backup before applying it.

The implementation uses the existing `DatabaseManager` connection. It does not introduce connection pooling and must not be called concurrently from multiple threads using the same manager/connection. A future worker-thread integration must create/own a distinct database connection per worker or use a verified pool that leases independent connections.

## Verification needed

1. Configure with the target Qt 6/MSVC kit and MySQL Connector/C++ package.
2. Build `HostelManagementSystem` and run `ctest --output-on-failure`.
3. Apply the attendance migration to a disposable test schema only.
4. Test duplicate upsert, invalid student ID/date, role rejection, list-by-date, list-by-student, and DB failure handling.
5. Integrate the service into the UI only after these checks pass.

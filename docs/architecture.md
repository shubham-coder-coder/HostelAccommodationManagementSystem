# Application architecture

## Layered design

1. **Presentation (`ui/`)**: Qt Widgets screens, view models, dialogs, and input validation feedback. A screen calls services and displays results; it does not construct SQL.
2. **Controller/service (`services/`)**: Use-case logic such as `allocateRoom`, `vacateRoom`, `transferRoom`, `recordPayment`, `reviewLeaveRequest`, and role authorization. This layer enforces rules before persistence.
3. **Domain models (`models/`)**: C++ classes representing `User`, `Student`, `Room`, `RoomAllocation`, `Payment`, `FeeCharge`, `Complaint`, `Visitor`, `VisitorEntry`, and `LeaveRequest`. Private members plus validated methods protect object state.
4. **Repository (`repositories/`)**: A repository per aggregate/module executes parameterized SQL, maps results into models, and isolates MySQL details.
5. **Database access (`include/database`, `src/database`)**: `DatabaseConfig` reads external settings; `DatabaseManager` owns the Connector/C++ connection; `Transaction` provides rollback-on-scope-exit for multi-step work.
6. **Persistence (`database/`)**: MySQL schema, constraints, indexes, relationships, and sample records.

## Example: room allocation

The Allocation screen gathers a student, room, and date. `AllocationService` checks user permission, student status, existing active allocation, room maintenance status, and available capacity. It opens a transaction, locks or safely re-reads the selected room, inserts an allocation, updates the occupied bed count and room status, and commits. Any failure before commit rolls back all changes. The unique generated-column index `uq_allocations_one_active_per_student` gives the database a second line of defence against duplicate active allocations.

The same transaction principle applies to checkout and transfer. Service checks alone are not enough for concurrent users; the database constraint and appropriate row locking must also protect integrity.

## GUI navigation

- Login screen → `AuthenticationService` → role-specific dashboard.
- Admin dashboard: wardens, students, rooms, allocations, payments, complaints, visitors, leave requests, reports, occupancy.
- Warden dashboard: student registration, room availability/allocation/checkout, complaints, visitor entries, leave review, permitted reports.
- Student dashboard: own profile/room/payment history/dues/complaints/leave requests.

Authorization must happen in the service layer on every operation, not just by hiding GUI buttons. A student ID from a GUI field must never be trusted as proof of ownership; student services should use the authenticated user identity to scope student operations.

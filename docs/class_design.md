# C++ class design and OOP mapping

## Current classes

- `DatabaseConfig`: a small value object that owns settings and validates whether required connection details are present.
- `DatabaseManager`: owns the Connector/C++ connection using `std::unique_ptr`; copy is disabled so the live connection cannot accidentally be duplicated.
- `Transaction`: references an existing connection, turns off autocommit, rolls back if `commit()` is not reached, and restores autocommit in its destructor.
- `StarterWindow`: a Qt `QMainWindow` that displays the foundation checkpoint and requests a connection test from `DatabaseManager`. It does not contain SQL.

## Planned domain models

| Class | Important members/operations | Notes |
|---|---|---|
| `User` | id, username, email, role, active | Common identity/authorization data. Password hash should not be casually exposed by a getter. |
| `Admin`, `Warden`, `StudentAccount` | role-specific policy or capabilities | Use inheritance only if a shared user interface/base abstraction provides a real benefit; role enum + policy/service composition may be cleaner. |
| `Student` | id, USN, name, department, semester, status | Encapsulated fields and validation. |
| `Room` | id, room number, block, capacity, occupied beds, status | Available beds derived as capacity minus occupied beds. |
| `RoomAllocation` | student, room, allocated/vacated dates, status | Historical record; only one active allocation per student. |
| `FeeCharge`, `Payment`, `PaymentAllocation` | assessed amount, money received, amount applied | Separate amounts owed from transactions received. |
| `Complaint` | student, room, category, description, status, resolution | Status transitions validated by a service. |
| `Visitor`, `VisitorEntry` | identity vs per-visit record | One visitor may visit more than once. |
| `LeaveRequest` | student, from/to dates, reason, status | Review action records reviewer and comments. |

## Planned service classes

`AuthenticationService`, `StudentService`, `RoomService`, `AllocationService`, `PaymentService`, `ComplaintService`, `VisitorService`, `LeaveService`, `ReportService`, and `AuthorizationService`.

## Planned repository classes

`UserRepository`, `StudentRepository`, `RoomRepository`, `AllocationRepository`, `PaymentRepository`, `ComplaintRepository`, `VisitorRepository`, `LeaveRepository`, and `ReportRepository`.

## OOP principles demonstrated

- **Encapsulation:** private model attributes, explicit methods, and validated state changes.
- **Abstraction:** services provide operations such as `allocateRoom()` without making the GUI understand SQL or transaction details.
- **Composition:** a service uses repository objects; a window uses services; `DatabaseManager` owns a connection. This is preferred to unnecessary inheritance.
- **Inheritance/polymorphism:** introduce only where interchangeable behavior is useful, such as a common report-export interface or authorization policy. It will not be forced into simple entities.
- **RAII:** `std::unique_ptr` releases connector objects, and `Transaction` rolls back when it leaves scope without a successful commit.
- **Exceptions and error translation:** repository/database exceptions are converted at service or UI boundaries into clear user messages while preserving useful diagnostic details in logs.

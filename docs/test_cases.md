# Verification checklist

## Current foundation checkpoint

| Test | Steps | Expected result |
|---|---|---|
| Qt startup | Build and run `HostelManagementSystem` | Project foundation window opens without a console-only workflow. |
| Valid database connection | Start MySQL, execute schema, create app user, edit `config/database.ini`, click Test MySQL connection | Success dialog shows server version and `hostel_management`. |
| Server unavailable | Stop MySQL service and click test | Error dialog; application remains open. |
| Incorrect password | Enter an incorrect local DB password and click test | Connection error appears; application does not crash. |
| Missing schema | Connect using an account without the schema or rename schema in local config | Helpful database-selection/access error. |
| Wrong configuration path | Temporarily move the copied executable-side config | Dialog tells you which config file was expected. |

## Required full-system tests as modules are added

| Test | Setup/action | Expected result |
|---|---|---|
| Valid login | Use a seeded demo account | Correct role dashboard opens. |
| Invalid login | Wrong password | Generic invalid-credentials message; no role/session created. |
| Duplicate USN | Register a student with an existing USN | Validation/duplicate message; no duplicate row. |
| Add room | Submit a valid room | Room appears with zero occupied beds and matching status. |
| Allocate available room | Allocate an eligible student to a room with free beds | Allocation and occupancy update commit together. |
| Allocate full/maintenance room | Choose full or maintenance room | Operation rejected; no database changes. |
| Allocate student twice | Allocate a student who already has an active allocation | Rejected by service and database unique constraint. |
| Vacate room | Checkout a student with an active allocation | Allocation history is closed and bed count decreases once. |
| Transfer room | Transfer to an available room | Old allocation closes, new one activates, occupancy on both rooms changes, transfer is recorded. |
| Failed transfer | Force new allocation insert to fail | Transaction rolls back; old allocation and both room counts remain correct. |
| Record payment | Store a positive payment and apply it to a charge | Payment history updates and due decreases by applied amount. |
| Invalid payment | Try zero or negative payment | Validation rejects it and no payment row is saved. |
| Submit complaint | Student submits complaint | Complaint appears in the student's own list and the staff queue. |
| Approve leave | Warden approves pending leave | Status/reviewer/comment/time update; unauthorized role is denied. |
| Student data isolation | Student attempts to query another student's record | Service rejects or scopes query to the authenticated student. |
| Database failure | Stop server while saving | Clear error and transaction rollback; application remains usable. |

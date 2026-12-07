# Fee ledger schema review

Before adding production foreign keys or integrating the ledger, run these read-only inspections against the intended database:

```sql
SHOW CREATE TABLE students;
SHOW CREATE TABLE payments;
SHOW CREATE TABLE rooms;
SHOW TABLE STATUS WHERE Name IN ('students', 'payments', 'rooms');
```

Confirm:
- Actual primary key names and signedness for student and payment IDs.
- Payment amount, status, date, and reference columns.
- Whether status `COMPLETED` means successfully collected in this project's existing implementation.
- Whether existing payments can be allocated to periods without changing their historical meaning.
- Whether tables use InnoDB and whether any relevant foreign keys already exist.

Do not send or publish database credentials. Do not run destructive schema scripts. Use a test database and a verified backup before applying any schema changes.

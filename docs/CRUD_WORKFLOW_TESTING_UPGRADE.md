# Upgrade 3 — CRUD and workflow testing

This upgrade adds a structured, repeatable verification plan to the integrated project. It does not claim the application has been compiled or that these tests have passed; run them on the Windows machine with the configured Qt/MSVC and MySQL environment.

## Safety first

1. Use a separate test database if possible. If you must use `hostel_accommodation_db`, take a verified backup first and use clearly identifiable test records.
2. Never run legacy scripts that drop or recreate tables against the existing database.
3. Do not share `config/database.ini`, passwords, or connection strings containing secrets in bug reports.
4. Record the exact first compiler/runtime/SQL error and the action that triggered it.

## A. Build and launch gate

- [ ] Configure and build the full project successfully.
- [ ] Launch the executable from the build output.
- [ ] Click **Test MySQL connection** and confirm success.
- [ ] Refresh each module and confirm the app stays responsive.
- [ ] Confirm empty results and database errors are shown safely rather than crashing.

## B. Students

- [ ] Add a uniquely named test student with valid values.
- [ ] Confirm the row appears after refresh and after restarting the app.
- [ ] Search by full name and by a partial name.
- [ ] Edit a field and verify the saved value.
- [ ] Try blank/invalid required values; confirm validation blocks them.
- [ ] Delete only the test student, if no allocation/payment dependencies exist; verify the result.

## C. Rooms

- [ ] Add a test room with valid capacity and fee.
- [ ] Search, edit, and refresh the room.
- [ ] Try zero/negative capacity and invalid fee values; confirm validation.
- [ ] Verify occupancy never exceeds capacity during allocation tests.
- [ ] Attempt deletion of a room with linked records; confirm it is safely blocked or handled.

## D. Allocations

- [ ] Allocate a test student to a room with available capacity.
- [ ] Verify the allocation and occupancy after refresh/restart.
- [ ] Try allocating the same student again while the first allocation is active.
- [ ] Try allocating to a full room.
- [ ] Vacate the test allocation and verify occupancy is updated exactly once.
- [ ] Confirm failed allocation/vacate operations do not leave partial changes.

## E. Payments

- [ ] Record a payment for a test student using a unique reference, if supported.
- [ ] Verify amount, date, status, and student association.
- [ ] Try a duplicate payment reference and confirm it is rejected if the schema requires uniqueness.
- [ ] Search, refresh, and export a receipt for the test payment.
- [ ] Test allowed status transitions and cancel any confirmation dialog to ensure no change occurs.
- [ ] Verify reports refresh and totals match the visible database records.

## F. Other modules

For complaints, visitors, and leave requests where present:
- [ ] Create a test record, search it, and refresh.
- [ ] Edit/update its status where the UI supports that operation.
- [ ] Validate required fields and invalid dates/values.
- [ ] Delete only a test record when deletion is supported and safe.

## G. Reports and exports

- [ ] Verify filters change the displayed rows as expected.
- [ ] Export CSV and open it in a spreadsheet editor.
- [ ] Check commas, quotes, non-ASCII text, and cells beginning with `=`, `+`, `-`, or `@` are handled safely.
- [ ] Compare report totals with direct, read-only database queries for the same date/filter range.
- [ ] Open an exported payment HTML record and check the displayed details.

## H. Failure handling

- [ ] Temporarily stop the database service only in a safe test environment; verify the app reports the connection failure without crashing.
- [ ] Restore the database service and reconnect/refresh.
- [ ] Test a missing or invalid configuration using a copy of the config file, never by exposing credentials.
- [ ] Confirm no destructive SQL is run automatically during startup.

## Completion rule

Mark a case **PASS** only after observing the result locally. Use **FAIL** for unexpected behaviour and **BLOCKED** when the build/environment prevents execution. A ZIP archive check is not a substitute for a successful compile or live database test.

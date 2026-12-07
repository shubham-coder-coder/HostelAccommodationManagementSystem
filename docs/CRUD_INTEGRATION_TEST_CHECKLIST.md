# CRUD and integration test checklist

Use this checklist after building the application on the Windows machine that has Qt, MSVC, and MySQL Connector/C++ installed. These checks are not marked passed until you execute them locally.

## Before testing
- [ ] Back up `hostel_accommodation_db`.
- [ ] Run `database/preflight_schema_readonly.sql` and confirm the selected database.
- [ ] Compare actual columns with the application's SQL queries; do not run legacy destructive schema scripts against an existing database.
- [ ] Confirm `config/database.ini` exists beside the executable and contains local credentials. Do not share this file.
- [ ] Build with the project's configured Qt/MSVC kit and resolve every compiler/linker error.

## Startup and database
- [ ] Application opens without crashing.
- [ ] Test MySQL connection reports the expected server and database.
- [ ] If connection fails, the message is useful and does not expose the password.
- [ ] Refresh each tab; existing rows appear and no tab crashes.

## Module checks
For each module below, test valid input, missing required values, invalid values, refresh, and search/filter behavior where available.

- [ ] Students: add a test student, search it, edit it if supported, delete only the test record if supported.
- [ ] Rooms: add a test room, search/filter it, verify capacity/occupied beds/occupancy percentage and maintenance status.
- [ ] Allocations: allocate a test student to a room, confirm a second active allocation is rejected, confirm capacity is enforced, then vacate and verify occupancy is updated.
- [ ] Payments: add a test payment, verify amount/date/method/status and student association, and confirm reports count its status correctly.
- [ ] Complaints: create a test complaint, search it, update status/resolution if supported.
- [ ] Visitors: create a test visitor entry, verify student association and entry/exit state.
- [ ] Leave requests: create a test request, verify dates/status and review details.
- [ ] Reports: compare each displayed total against a direct, read-only SQL aggregate on the same data.

## CSV export
- [ ] Export each tab with no search filter.
- [ ] Apply a search filter and export again; only visible rows should be included.
- [ ] Confirm hidden/internal columns are omitted.
- [ ] Test names/notes containing commas, quotes, and newlines.
- [ ] Open the file in a text editor and spreadsheet; confirm UTF-8 text displays correctly.
- [ ] Confirm spreadsheet-sensitive values are handled as documented by the CSV export safety upgrade.

## Finish
- [ ] Remove only the test records you created, or restore the pre-test backup if appropriate.
- [ ] Restart the application and verify it still opens.
- [ ] Record any failures with the exact tab, action, and error message; never include passwords.
- [ ] Do not call the project fully verified until build, database, and module checks pass.

## Scope note
This checklist does not itself implement missing edit/delete workflows. If a module lacks an operation, record it as a remaining implementation item rather than marking the test passed.

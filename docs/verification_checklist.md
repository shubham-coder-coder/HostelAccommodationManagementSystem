# Verification checklist

- [ ] Confirm the project config points at the correct local database and keep credentials private.
- [ ] Build with Qt 6.12 MSVC 2022 64-bit and the installed Connector/C++ package.
- [ ] Test connection with a non-production database copy.
- [ ] Add/edit a test student and verify search and refresh.
- [ ] Add/edit a test room and check that capacity cannot be reduced below occupancy.
- [ ] Allocate and vacate a test student; verify allocation status and room occupancy after each action.
- [ ] Record a test payment; confirm the live payment table uses the expected `notes` column.
- [ ] Submit/update a complaint; check the complaint table columns and status enum.
- [ ] Check in/out a visitor; check both `visitors` and `visitor_entries` tables.
- [ ] Apply/review a leave request; check `leave_requests` columns and status enum.
- [ ] Check that database errors are understandable and no unwanted schema changes occurred.

This checklist has not been marked complete. The current source package has not been built or tested against the user's Windows installation.

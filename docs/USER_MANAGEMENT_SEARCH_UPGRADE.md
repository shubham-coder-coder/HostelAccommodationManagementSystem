# Upgrade 16 — User Management Search

## Added
The administrator's Manage users dialog now has a live, case-insensitive filter covering username, role, active status, failed-login count, and creation time. Filtering is applied to the rows already loaded in the table and does not modify database records.

## Database
No migration required.

## Test later
1. Open Manage users as an ADMIN.
2. Search for a known username, then clear the search.
3. Search for `ADMIN`, `STAFF`, `Yes`, and `No` to verify role/status matching.
4. Confirm hiding rows does not change the selected account or modify records.
5. Refresh and verify the filter continues to work on the reloaded list.

## Status
Integrated into the cumulative source ZIP. ZIP integrity checked; not compiled or run in the user's Qt/MSVC environment.

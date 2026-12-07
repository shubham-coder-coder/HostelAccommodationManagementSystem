# Visitor Search Upgrade

The Visitors tab now includes a live, case-insensitive search field. It filters the currently loaded visitor log by visitor name, phone, student name, USN, relationship, purpose, entry/exit timestamps, and visit status. Clearing the field restores all rows. Refresh reloads the database rows and reapplies the current search. This is a client-side table filter and does not alter database records or schema.

## Manual check
1. Open the Visitors tab with the existing visitor tables configured.
2. Search for a visitor name, phone number, student name/USN, purpose, or `INSIDE`/`EXITED`.
3. Confirm unrelated rows are hidden and clearing the field restores them.
4. Refresh while a search is active and confirm the filter remains applied.

Compilation and live MySQL testing have not been performed for this packaged change.

# Room Allocation Search Upgrade

The Room Allocation tab now includes a live, case-insensitive search field. It filters the currently loaded allocation rows by student name, USN, room number, block, allocation date, vacated date, status, and notes. The search is local to the table and does not issue a database query for every keystroke. Refreshing allocations reloads the data and reapplies the current search text.

## Manual check
1. Open the Room Allocation tab with allocation records present.
2. Search for part of a student name or USN; confirm matching records remain visible.
3. Search by room number, block, status, or notes.
4. Clear the field and confirm all loaded rows return.
5. Refresh while a search is active and confirm the filter remains applied.

This is a UI-only change and does not modify database tables. Compilation and live database testing have not been performed as part of packaging this ZIP.

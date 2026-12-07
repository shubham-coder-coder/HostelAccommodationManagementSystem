# Room Search Upgrade

The Rooms tab now has a live, case-insensitive search box. It filters the loaded room table by room number, block, floor, room type, capacity, occupied beds, monthly fee, and status. Clearing the box restores all loaded rooms. Search is performed on the already-loaded table and does not issue extra SQL queries or modify database records.

## Manual verification
1. Build with the project's configured Qt 6 and MySQL Connector/C++ kit.
2. Open the Rooms tab and wait for the room table to load.
3. Search for a known room number and verify unrelated rows hide.
4. Search by block, type (for example `DOUBLE`), or status.
5. Clear the search and verify all loaded rows return.
6. Refresh while a search is active and verify the filter remains applied.

Build and live database testing are environment-dependent and have not been performed by this packaging step.

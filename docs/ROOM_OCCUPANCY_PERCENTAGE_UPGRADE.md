# Room Occupancy Percentage Upgrade

The Rooms table now displays an **Occupancy %** column calculated from the room's existing `occupied_beds` and `capacity` values. It is calculated in the UI and does not require a database migration or modify stored data. Rooms with a non-positive capacity display `N/A`. The existing room columns retain their positions so edit/delete actions continue to use the same indices.

## Manual check
1. Build and run the project with the existing Qt/MySQL setup.
2. Open **Rooms** and click **Refresh**.
3. Confirm that a room with capacity 4 and 2 occupied beds displays `50.0%`.
4. Confirm that a room with capacity 4 and 0 occupied beds displays `0.0%`.
5. Use the room search box to search for `50.0%` and confirm matching rows remain visible.
6. Edit a room and verify the room number, block, floor, type, capacity, fee, and status still populate correctly.

Compilation and live-database testing were not performed while preparing this archive.

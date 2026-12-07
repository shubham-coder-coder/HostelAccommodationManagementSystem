# Status Badges UI Upgrade

## Included
- Added consistent semantic status-cell styling for Students, Rooms, Room Allocation, Payments, Complaints, Visitors, and Leave Requests tables.
- Positive, pending/in-progress, and inactive/negative statuses receive distinct readable foreground/background colors and bold centered labels.
- Status tooltips retain the original database value.
- Styling is applied after each table refresh and does not alter SQL, database records, or status values.

## Notes
- Uses Qt Widgets only; no new third-party dependencies or schema changes.
- The archive includes all files from the prior Room Occupancy Progress Upgrade.
- Compilation/runtime testing has not been performed in the target Windows Qt/MSVC environment.

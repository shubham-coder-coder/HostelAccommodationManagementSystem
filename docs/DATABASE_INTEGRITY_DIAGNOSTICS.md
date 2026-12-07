# Read-only integrity diagnostics

Run `database/integrity_diagnostics_readonly.sql` only after selecting the intended database and reviewing its actual columns in `database/preflight_schema_readonly.sql`.

The queries report:
1. Students with multiple active allocations.
2. Rooms with more active allocations than their capacity.
3. Differences between `rooms.occupied_beds` and allocations marked active through `active_student_id`.
4. Active allocations that point to a missing room.

These queries do **not** fix data and do not alter the schema. Investigate each result before changing records; legacy data and local schema variations can affect interpretation. The script assumes the columns listed in its header. If a query fails because your schema differs, stop and use the preflight report rather than running a schema reset.

No live database run or application build was performed for this package.

# Room Occupancy Visual Indicators

The Rooms tab now colors the Occupancy % cell to make capacity easier to scan:

- Green: no beds occupied.
- Yellow: some beds occupied, but capacity has not been reached.
- Red: occupied beds are at or above capacity.

Hover over the occupancy cell to see the occupied-bed count and capacity. The indicator is calculated from the existing `occupied_beds` and `capacity` values; it does not modify the database.

## Manual check

1. Open the Rooms tab and refresh.
2. Check a room with zero occupied beds, a partially occupied room, and a full room if available.
3. Hover over each Occupancy % cell and confirm the tooltip shows `occupied of capacity beds occupied`.
4. Search for a room and refresh; the current room search should still work.

Compilation and live database testing have not been performed as part of this ZIP preparation.

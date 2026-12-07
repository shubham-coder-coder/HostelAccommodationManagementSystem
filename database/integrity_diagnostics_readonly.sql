-- Read-only integrity diagnostics for hostel_accommodation_db.
-- Select the intended schema before running. No data is modified.
-- Assumes the current schema has rooms(room_id, room_number, capacity, occupied_beds)
-- and allocations(room_id, student_id, active_student_id, status).
-- If a column is missing, stop and compare with preflight_schema_readonly.sql.

-- 1) Active allocations whose student appears more than once.
SELECT active_student_id AS student_id, COUNT(*) AS active_allocation_count
FROM allocations
WHERE active_student_id IS NOT NULL
GROUP BY active_student_id
HAVING COUNT(*) > 1
ORDER BY active_allocation_count DESC, student_id;

-- 2) Rooms where active allocations exceed capacity.
SELECT r.room_id, r.room_number, r.capacity,
       COUNT(a.allocation_id) AS active_allocation_count
FROM rooms r
LEFT JOIN allocations a
       ON a.room_id = r.room_id
      AND a.active_student_id IS NOT NULL
GROUP BY r.room_id, r.room_number, r.capacity
HAVING COUNT(a.allocation_id) > r.capacity
ORDER BY active_allocation_count DESC, r.room_number;

-- 3) Stored occupied_beds compared with active allocation records.
-- Review mismatches before changing anything; historical/manual data may explain them.
SELECT r.room_id, r.room_number, r.occupied_beds,
       COUNT(a.allocation_id) AS counted_active_allocations,
       (r.occupied_beds - COUNT(a.allocation_id)) AS difference
FROM rooms r
LEFT JOIN allocations a
       ON a.room_id = r.room_id
      AND a.active_student_id IS NOT NULL
GROUP BY r.room_id, r.room_number, r.occupied_beds
HAVING r.occupied_beds <> COUNT(a.allocation_id)
ORDER BY ABS(r.occupied_beds - COUNT(a.allocation_id)) DESC, r.room_number;

-- 4) Active allocations that reference a missing room (should normally be prevented by FK).
SELECT a.allocation_id, a.student_id, a.room_id, a.status
FROM allocations a
LEFT JOIN rooms r ON r.room_id = a.room_id
WHERE a.active_student_id IS NOT NULL
  AND r.room_id IS NULL
ORDER BY a.allocation_id;

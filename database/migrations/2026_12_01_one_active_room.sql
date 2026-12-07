-- Run in the existing hostel schema. Resolve any rows returned here in the
-- Allocations screen: keep the actual room ACTIVE and vacate the others.
SELECT s.usn, a.student_id, GROUP_CONCAT(a.allocation_id ORDER BY a.allocation_id) AS active_allocation_ids
FROM allocations a JOIN students s ON s.student_id=a.student_id
WHERE a.status='ACTIVE'
GROUP BY s.usn, a.student_id HAVING COUNT(*) > 1;

-- VACATED rows produce NULL, so each student's full allocation history is retained.
SET @room_guard_sql = IF(EXISTS (
    SELECT 1 FROM information_schema.columns WHERE table_schema=DATABASE()
    AND table_name='allocations' AND column_name='active_student_id'
), 'SELECT 1', 'ALTER TABLE allocations ADD COLUMN active_student_id BIGINT UNSIGNED GENERATED ALWAYS AS (CASE WHEN status=''ACTIVE'' THEN student_id ELSE NULL END) STORED');
PREPARE room_guard FROM @room_guard_sql;
EXECUTE room_guard;
DEALLOCATE PREPARE room_guard;

-- A duplicate-key error here means active duplicates still need review. After
-- correcting them, rerun this script. No existing allocation is overwritten.
SET @room_guard_sql = IF(EXISTS (
    SELECT index_name FROM information_schema.statistics WHERE table_schema=DATABASE()
    AND table_name='allocations' AND non_unique=0 GROUP BY index_name
    HAVING COUNT(*)=1 AND MAX(column_name)='active_student_id'
), 'SELECT 1', 'ALTER TABLE allocations ADD UNIQUE KEY uq_allocations_one_active_per_student (active_student_id)');
PREPARE room_guard FROM @room_guard_sql;
EXECUTE room_guard;
DEALLOCATE PREPARE room_guard;

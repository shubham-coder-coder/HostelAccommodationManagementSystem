-- Upgrade 4: additive fee-ledger foundation.
-- Review and run in a TEST database first. This does not modify existing tables.
-- It intentionally omits a foreign key until the live students.student_id type,
-- engine, and existing constraints have been verified.
-- Requires MySQL 8.0+.

CREATE TABLE IF NOT EXISTS student_fee_periods (
    fee_period_id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
    student_id BIGINT UNSIGNED NOT NULL,
    period_start DATE NOT NULL,
    period_end DATE NOT NULL,
    due_date DATE NOT NULL,
    amount_due DECIMAL(12,2) NOT NULL,
    currency_code CHAR(3) NOT NULL DEFAULT 'INR',
    notes VARCHAR(500) NULL,
    created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    updated_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP
        ON UPDATE CURRENT_TIMESTAMP,
    PRIMARY KEY (fee_period_id),
    UNIQUE KEY uq_student_fee_period (student_id, period_start, period_end),
    KEY idx_fee_due_date (due_date),
    KEY idx_fee_student_period (student_id, period_start),
    CONSTRAINT chk_fee_period_dates CHECK (period_end >= period_start),
    CONSTRAINT chk_fee_amount_due CHECK (amount_due >= 0)
) ENGINE=InnoDB;

-- Maps a payment to a fee period. This permits one payment to be split across
-- periods and a period to be paid by multiple payments. Validate actual payment
-- status and payment_id types before integrating with the application.
CREATE TABLE IF NOT EXISTS fee_payment_allocations (
    allocation_id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
    fee_period_id BIGINT UNSIGNED NOT NULL,
    payment_id BIGINT UNSIGNED NOT NULL,
    amount_allocated DECIMAL(12,2) NOT NULL,
    allocated_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    notes VARCHAR(500) NULL,
    PRIMARY KEY (allocation_id),
    KEY idx_fee_alloc_period (fee_period_id),
    KEY idx_fee_alloc_payment (payment_id),
    CONSTRAINT chk_fee_alloc_amount CHECK (amount_allocated > 0),
    CONSTRAINT fk_fee_alloc_period
        FOREIGN KEY (fee_period_id) REFERENCES student_fee_periods(fee_period_id)
        ON UPDATE RESTRICT ON DELETE RESTRICT
) ENGINE=InnoDB;

-- No foreign key to payments is created here because existing project versions
-- may use different payment primary-key names/types. Add it only after inspection.
-- This query is a starting point for balances; integrate payment status filtering
-- after confirming the real `payments` schema.
SELECT
    fp.fee_period_id,
    fp.student_id,
    fp.period_start,
    fp.period_end,
    fp.due_date,
    fp.amount_due,
    COALESCE(SUM(fpa.amount_allocated), 0.00) AS amount_allocated_before_status_filter,
    GREATEST(fp.amount_due - COALESCE(SUM(fpa.amount_allocated), 0.00), 0.00) AS provisional_balance
FROM student_fee_periods AS fp
LEFT JOIN fee_payment_allocations AS fpa
    ON fpa.fee_period_id = fp.fee_period_id
GROUP BY
    fp.fee_period_id, fp.student_id, fp.period_start, fp.period_end,
    fp.due_date, fp.amount_due
ORDER BY fp.due_date, fp.student_id;

-- IMPORTANT: the provisional query above does not join/filter payment status.
-- Do not treat its totals as authoritative until payment allocations are linked
-- to valid settled payments in application logic or a verified view.

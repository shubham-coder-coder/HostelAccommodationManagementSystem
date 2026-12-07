# Reports and export review guide

## Reconciliation checklist
- [ ] Identify the exact query and status rules behind each report.
- [ ] Record date filter semantics and timezone assumptions.
- [ ] Confirm the report's row grain (one row per room, allocation, charge, or payment).
- [ ] Ensure joins preserve that grain and cannot duplicate monetary amounts.
- [ ] Reconcile row counts and totals to independent read-only SQL queries.
- [ ] Check refunded, voided, pending, and failed payment behavior explicitly.
- [ ] Check outstanding balance calculations against the fee-period ledger, if deployed.
- [ ] Check CSV encoding, delimiters, quoting, line breaks, and headers.
- [ ] Apply role permissions and minimize exported personal data.
- [ ] Keep sample inputs, expected outputs, actual outputs, and reviewer notes.

## Financial report cautions
Do not label a total "collected" until payment statuses are mapped to the project's real business rules. Do not label a value "outstanding" until charges and payments/allocations are matched to the same student and fee period. If schema compatibility or status semantics are uncertain, label the report as unverified rather than presenting it as authoritative.

## CSV safety
Spreadsheet software may interpret cells beginning with `=`, `+`, `-`, or `@` as formulas. If exports may contain user-controlled text, apply a documented CSV-injection mitigation appropriate to the target spreadsheet workflow while preserving the underlying database values.

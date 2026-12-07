# Upgrade 7 — Reports and Export Verification

This upgrade carries forward the existing project and adds report/export validation guidance and test templates.

## Status and limitations
These are verification tools and checklists, not proof that reports currently pass. The source has not been compiled or run against the user's live database as part of packaging this archive. Existing schema variants may use different column names and types. Review SQL against the actual schema before trusting totals.

## Report definitions to verify
- Occupancy: count occupied rooms/beds using the application's actual allocation rules and date semantics.
- Fee collection: sum confirmed/posted payments only, using the project's actual payment-status definitions.
- Outstanding balances: calculate from assessed charges minus valid allocations/payments for the same student and fee period. Do not infer the balance from a single status field.
- Payment history: preserve payment IDs, dates, amounts, methods/references, and statuses without silently dropping rows.
- CSV exports: use stable headers, consistent date and decimal formats, UTF-8 encoding, and correct CSV quoting.

## Before accepting totals
1. Compare each report against a small manually calculated test dataset.
2. Check empty results, one row, multiple rows, zero amounts, and boundary dates.
3. Verify that joins do not multiply totals.
4. Verify that cancelled/voided/refunded records follow documented business rules.
5. Confirm totals and row counts against direct read-only SQL queries for the same filter window.
6. Open CSV output in a text editor and a spreadsheet; check commas, quotes, newlines, non-ASCII names, and leading zeros.
7. Do not export secrets or unrestricted personal data.

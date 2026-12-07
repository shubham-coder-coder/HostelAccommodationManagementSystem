# Upgrade 15 — Administrative Audit CSV Export

## Added
- The Administrative account audit window now has an **Export audit CSV** action.
- Exports the audit rows currently loaded in the window (up to the existing 500-row query limit).
- CSV values are quoted and embedded quotation marks escaped.

## Use
Open **Manage users → View admin audit → Export audit CSV**, then choose a destination.

## Notes
- The audit table must exist; apply `database/admin_account_audit_additive.sql` if it has not already been applied.
- The export contains administrative account actions and may include usernames and operational details. Store it securely.
- The window currently loads the latest 500 audit rows; export does not include older rows beyond that limit.
- This upgrade is packaged with all earlier upgrades. ZIP integrity was checked; compilation and live database testing are deferred to the final whole-project test phase.

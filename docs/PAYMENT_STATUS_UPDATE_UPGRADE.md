# Payment status update

The Payments tab now has **Update selected status**. Select a payment row, choose `COMPLETED`, `PENDING`, `FAILED`, or `REFUNDED`, and confirm the change. The update uses a prepared SQL statement, refreshes the payment table and reports, and does not delete the payment row.

Important controls:
- This action changes the status on the existing record; it does not create an immutable audit trail.
- Use it only for authorized staff and only after verifying the payment externally.
- The current project still does not provide role-based access control; until that is implemented, anyone with access to the application may be able to use the action.
- Test status changes and report totals on a backed-up/test database before real financial use.

Test steps:
- [ ] Cancel the dialog; confirm no change.
- [ ] Change a test payment status and confirm the table refreshes.
- [ ] Confirm report totals refresh and status is categorized as intended.
- [ ] Try a missing/changed row and confirm an error is shown.
- [ ] Verify a payment receipt reflects the updated status.

Added to source; compilation and live MySQL testing remain pending.

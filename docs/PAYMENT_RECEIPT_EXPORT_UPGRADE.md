# Printable payment record export

Select a row in the Payments tab and click **Export selected receipt (HTML)**. Choose a destination; the app saves a printable HTML payment record and attempts to open it in the default browser.

The document reproduces values already displayed in the selected table row. HTML values are escaped before insertion. It is explicitly labeled as a payment record, not a tax invoice or independent confirmation of bank settlement.

This feature does not calculate outstanding fees, issue unique invoice numbers, or replace a statutory receipt workflow. Those require confirmed billing rules and review of applicable requirements.

Testing checklist:
- [ ] Select a payment and export its HTML record.
- [ ] Verify student, USN, amount, date, method, type, status, reference, and remarks.
- [ ] Test fields containing ampersands, quotes, and angle brackets.
- [ ] Print or save as PDF from the browser.
- [ ] Confirm no file is created when the save dialog is cancelled.
- [ ] Verify the app handles a file-write failure with a visible error.

This feature was added to source but not compiled or tested against the local MySQL database in this environment.

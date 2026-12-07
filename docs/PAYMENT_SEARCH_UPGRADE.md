# Payment Search Upgrade

Adds a live, case-insensitive search field to the Payments tab. Search covers the visible payment details: student name, USN, amount, date, method, type, status, transaction reference, and remarks. The payment/student identifier columns remain hidden and are not searched. Clearing the field restores all loaded rows. Refreshing or recording a payment reapplies the current search.

## Manual check
1. Open the Payments tab with payment records available.
2. Search for part of a student name, USN, amount, method, status, or transaction reference.
3. Confirm only matching rows remain visible.
4. Clear the field and confirm all loaded rows return.
5. Refresh and record a payment, confirming the filter remains applied.

No database schema changes are made. This upgrade has not been compiled or tested against a live MySQL server in this environment.

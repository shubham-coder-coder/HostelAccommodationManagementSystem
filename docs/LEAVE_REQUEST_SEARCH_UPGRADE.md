# Leave Request Search Upgrade

The Leave Requests tab now includes a live, case-insensitive search field. It matches student name, USN, from/to dates, reason, applied timestamp, status, and review comment. Clearing the field restores all rows. Refresh reloads data and reapplies the current search.

## Manual verification
1. Open Leave Requests with the database configured.
2. Search for a known student name or USN.
3. Search for a status such as `PENDING`, or a word in a reason/comment.
4. Clear the field and confirm all rows return.
5. Refresh while a search is active and confirm the filter remains.

No database schema changes are required. Compilation and live database testing were not performed for this packaged change.

# Complaint Search Upgrade

Adds a live, case-insensitive search field to the Complaints tab. It filters the already loaded table without issuing extra database queries and supports student name, USN, room, category, description, priority, status, complaint date, and resolution comment. The hidden complaint ID is excluded. Clearing the search restores all loaded rows, and refreshing the complaint list reapplies the current search.

## Manual verification
1. Build and launch the application with a configured database.
2. Open Complaints and enter a unique student name or USN; confirm matching rows remain.
3. Search a category, priority, status, room label, description word, date fragment, and resolution word.
4. Enter text that matches no rows, then clear it.
5. Refresh while a search is active and confirm the filter remains applied.

Build and live-database testing must be performed in the target Windows/Qt environment.

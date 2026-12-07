# Workspace Status Bar Upgrade

This UI-only upgrade adds a persistent status-bar summary for the active section. When a table is active, it shows the number of currently visible rows; on non-table pages such as the dashboard, it shows a simple ready state. The status is refreshed when navigating between sections and when table rows are inserted, removed, reset, or resized. This is presentation-only and does not alter database queries, schema, permissions, or records.

Build and runtime testing are intentionally deferred until the planned combined UI verification pass.

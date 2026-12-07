# Dashboard Live Metrics Upgrade

This upgrade adds a Dashboard page to the existing HostelOS-inspired Qt Widgets UI.

## Included
- Dashboard is the first item in the sidebar and opens by default.
- Four summary cards: total students / active students, active rooms, bed occupancy, and pending + unpaid payment amount.
- Metrics are queried from the connected MySQL database; no sample or hard-coded business totals are shown.
- Each card degrades to an unavailable message if its specific table/columns are not present, and a connection error is reported in the top status area.
- A Refresh overview button and Ctrl+R on the Dashboard re-query the database.
- Existing modules, dark/light mode, navigation, account tools, and CSV exports are retained.

## Safety
This change adds no database migrations and performs no writes. It only runs read-only SELECT queries. The pending-payment card totals records whose status is `PENDING` or `UNPAID`; its displayed amount uses the database's currency without assuming a currency symbol.

## Verification note
The ZIP archive integrity is checked when packaged. This environment does not have the user's Windows Qt/MSVC toolchain, so this source change is not represented as compiled or runtime-tested. Perform the project's planned single final build/test pass after the remaining UI upgrades are complete.

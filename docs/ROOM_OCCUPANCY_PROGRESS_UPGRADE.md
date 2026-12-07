# Room Occupancy Progress Upgrade

The Rooms table now displays occupancy as a compact progress bar with a percentage label. The underlying occupancy text item remains in the table so searching and CSV export continue to use the actual percentage. Tooltips show occupied and total beds. Values are clamped to 0–100% for display, and zero-capacity rooms show N/A.

This is a presentation-only change. It does not modify database schema or write any database values.

Build and runtime verification have not been performed in the Windows Qt/MSVC environment.

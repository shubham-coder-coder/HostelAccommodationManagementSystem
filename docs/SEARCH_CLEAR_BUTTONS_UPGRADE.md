# Search Clear Buttons UI Upgrade

## Changes
- Added built-in clear buttons to Students and Rooms search fields.
- Added a clear button to the Manage Users filter field.
- Existing search/filter signals remain unchanged; clearing a field automatically restores the unfiltered table through the existing textChanged handlers.
- All prior UI, dashboard, theme, occupancy, and status badge work is retained.

## Compatibility
Uses `QLineEdit::setClearButtonEnabled(true)` from Qt Widgets; no new dependencies or database changes.

## Verification
Source changes and ZIP structure should be checked; a full Qt/MSVC build has not been performed.

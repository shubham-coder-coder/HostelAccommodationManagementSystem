# Dashboard layout corrections

## Changes
- Wrapped the dashboard content in a resizable `QScrollArea`, so charts and legends remain reachable on shorter screens and at higher Windows display scaling.
- Wrapped the navigation sidebar in its own vertical scroll area so lower navigation entries do not disappear below the viewport.
- Shortened the header connection badge to `DB Connected` / `DB Offline`; full diagnostics remain available in the tooltip rather than expanding the header.
- Kept the existing dashboard metrics, chart widgets, actions, and tab order intact.

## Apply database configuration
Copy `config/database.ini.example` to `config/database.ini` and enter the local MySQL credentials. Do not commit or share the populated file.

## Verification
This package has been checked for ZIP integrity and source edits. A full Qt/MSVC build and runtime verification must still be performed in Qt Creator on the target Windows machine.

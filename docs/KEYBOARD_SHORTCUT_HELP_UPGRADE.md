# Keyboard Shortcut Help Upgrade

## Added
- Press **F1** to open an in-app reference for the application's current keyboard shortcuts.
- The help text documents search focus, section navigation, refresh, CSV export, table-cell copy, and opening the help itself.
- Uses the existing Qt Widgets message-box pattern; no new dependency or database change.

## Shortcuts documented
- `Ctrl+F`: focus/select the active section's search field when available.
- `Ctrl+1` through `Ctrl+9`: switch to the corresponding main section when present.
- `Ctrl+R`: refresh the current section.
- `Ctrl+E`: export the current table to CSV.
- `Ctrl+C`: copy selected table cells.
- `F1`: show this help.

## Verification
This is a source-level UI change. Build and interactive verification are intentionally deferred until the planned combined UI verification pass.

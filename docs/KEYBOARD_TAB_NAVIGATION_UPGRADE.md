# Keyboard Tab Navigation Upgrade

## Change
Added window-level shortcuts `Ctrl+1` through `Ctrl+9` to switch directly to the matching main application section (in the same order as the tab widget). This complements the existing `Ctrl+F` search focus, `Ctrl+R` refresh, `Ctrl+E` CSV export, and table copy shortcuts.

## Safety and scope
- UI-only change; no database schema, query, or stored data changes.
- A shortcut only switches when its target index exists.
- Build and runtime verification are intentionally deferred until the planned combined verification pass.

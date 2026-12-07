# Upgrade 22 — Desktop UI Refresh

## What changed
- Added a consistent light theme for the main window, tabs, buttons, forms, tables, headers, scrollbars, menus, tooltips, and dialogs.
- Improved the title, signed-in subtitle, and connection-status visual hierarchy.
- Added clear hover, pressed, selected, focus, and disabled states for common controls.
- Kept the UI native to Qt Widgets: no external theme library, image assets, database migration, or additional CMake dependency is required.
- Existing event handlers, database operations, permissions, keyboard shortcuts, and CSV export flows are unchanged.

## Notes
This is a styling-focused upgrade intended to improve readability and consistency without changing application behavior. Build and visually inspect it with the project's Qt 6 MSVC kit on Windows. Confirm the theme is readable at the screen scaling used on the target machine.

# UI Theme Consistency Upgrade

This upgrade builds on the dashboard/live-metrics and persistent dark/light theme work.

## Changes
- Extended dark and light QSS coverage to multi-line text editors, date-time editors, checkboxes, radio buttons, group boxes, progress bars, tool buttons, and disabled form controls.
- Improved focus and dropdown states for form inputs.
- Applied consistent dialog and message-box button sizing.
- Preserved existing navigation, dashboard metrics, data access, and theme preference behavior.

## Notes
- Styling-only change; no database schema or query changes.
- Build and visually verify both theme modes in Qt Creator before release.

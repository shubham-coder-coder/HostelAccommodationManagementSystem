# Dashboard UI Audit Fix — v18

This increment addresses the dashboard/header/sidebar issues listed in the supplied visual audit.

## Implemented

- Replaced the single crowded header row with a brand/status row and two action rows. Header actions no longer rely on a horizontal scroll area, so the scrollbar track and clipped action labels are removed.
- The connection indicator is beside the brand, uses a restrained border, stays on one line, and keeps diagnostic details in its tooltip instead of overflowing the header.
- Fixed the product title contrast for both light and dark themes.
- Standardized sidebar section spacing and replaced HTML `display:flex` in the profile footer with native Qt layouts. The username and role are now separate widgets and the username can be clipped safely with a tooltip instead of being clipped by the sidebar border.
- Kept navigation labels with normal ampersands/spaces (`Rooms & Beds`, `Reports & Insights`) and replaced the bright yellow room-allocation key emoji with a neutral directional glyph.
- Increased dashboard heading top padding and made the subtitle more legible in dark mode.
- Reworked the KPI grid to four equal-width cards: Total students, Active rooms, Bed occupancy, and Pending dues. This removes the stretched pending-dues card and prevents the bed-occupancy KPI from spanning two columns.
- Removed redundant occupancy detail text and replaced repeated room/student descriptions with more useful context.
- Made the four dashboard quick actions use a consistent secondary style and replaced the cramped shortcut string with a short F1 help hint.
- Standardized chart headings to title case. Occupancy and complaint donuts use the same ring geometry; an empty complaints dataset now displays `0% / No data` rather than a misleading `100% Resolved`.
- Added a payment-data unavailable state to the fee chart. When data exists, the chart now includes horizontal grid lines and a labelled rupee scale; zero-value series do not render fake bars.
- Added left padding and a timestamp to the workspace status bar.
- Reduced chart minimum dimensions so the dashboard is more likely to fit common laptop viewports without horizontal overflow.

## Verification status

- Source-level review and ZIP integrity checks are performed for this delivery.
- CMake configuration was attempted in the packaging environment, but Qt 6.8+ development files are not installed there, so compilation and visual runtime checks could not be performed.
- Please verify in Qt Creator at 1366×768 and 1920×1080, with Windows scaling at 100%, 125%, and 150%. Check both light and dark themes, administrator and non-administrator sessions, and the dashboard with payments/complaints tables unavailable.

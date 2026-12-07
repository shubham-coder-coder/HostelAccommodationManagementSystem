# UI Visual QA Checklist — v18

Use this checklist on Windows after building with the project's supported Qt 6 toolchain.

- [ ] At 1366×768, all header action labels are fully readable and do not overlap native window controls.
- [ ] No horizontal gray scroll track appears below the header actions.
- [ ] Connection badge remains one line for connected and disconnected states; details are available via tooltip.
- [ ] Product title is legible in light and dark themes.
- [ ] Sidebar profile name, avatar, role, and divider remain within sidebar bounds at 100%, 125%, and 150% scaling.
- [ ] Sidebar labels render as `Rooms & Beds` and `Reports & Insights`.
- [ ] Dashboard title has breathing room; subtitle remains readable in both themes.
- [ ] Four KPI cards have balanced widths and no card has a large empty placeholder area.
- [ ] Payment-table failure shows `N/A` and an explanatory detail; fee chart shows an unavailable state instead of stray `₹0` labels.
- [ ] Quick-action buttons share the same visual weight and keyboard help hint is readable.
- [ ] Occupancy and complaint donuts have matching ring thickness and typography; empty complaint data does not show 100% resolved.
- [ ] Fee chart grid, rupee scale, labels, and zero values remain legible at laptop width.
- [ ] Status bar has visible left padding and updates its timestamp.
- [ ] Test 1366×768 and 1920×1080, light/dark themes, Admin and Warden/Student roles.

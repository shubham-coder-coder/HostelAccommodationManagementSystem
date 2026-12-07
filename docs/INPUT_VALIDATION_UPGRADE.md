# Input Validation Upgrade

This upgrade adds client-side validation before student inserts/updates:

- New student records require the existing mandatory fields.
- Phone numbers must contain 7–15 digits after removing formatting characters; a plus sign and spaces are accepted.
- Optional email addresses are checked for a basic `local@domain.tld` shape.
- Editing a student applies the same phone-length rule when a phone number is supplied.

This is usability validation, not a substitute for database constraints. Do not change the existing database schema just to apply this upgrade.

## Manual test checklist

1. Build with the same Qt/MSVC kit and Connector/C++ package used by the project.
2. Try adding a student with an empty required field; the app should show a warning and not insert.
3. Try phone values `123`, `1234567`, and a formatted number such as `+91 98765 43210`; only the latter two should pass the phone-length rule.
4. Try an invalid email such as `abc` and a plausible address such as `student@example.com`.
5. Edit an existing student with a short phone number and confirm it is rejected.
6. Verify a valid student insert/update and refresh the list.
7. Check that cancelled dialogs do not change data.

Build and live database tests must be performed on the target Windows machine; this package does not claim those tests have been run.

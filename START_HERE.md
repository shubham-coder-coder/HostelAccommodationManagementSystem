# December project review update

1. Extract the complete project into a fresh directory.
2. In MySQL Workbench, select the schema used by your existing installation. Run `database/migrations/2026_12_01_project_review.sql`. The script adds a recovery-code hash and the `active_students` view. It may be run again. A new database created using the updated `database/schema.sql` includes both.
3. Open `CMakeLists.txt` in Qt Creator. Select your usual Qt 6 MSVC 64-bit kit and Connector/C++ installation. Configure and build in a fresh build directory. Use your working database settings in `config/database.ini` beside the newly built executable. Run the new build.
4. After a successful sign-in, save the one-time recovery code privately. To demonstrate recovery, log out and use **Forgot password?** with the username, saved code and a matching pair of new passwords. Sign in again and save the replacement code. If someone already forgot their password before receiving a code, the existing administrator reset remains available.
5. To demonstrate validation, try letters inside a phone number on Add student, then correct it on the same form. To demonstrate inactivity, vacate any current allocation, select **Deactivate Student** and check the Students and Payments screens. In Workbench, run `SELECT * FROM active_students;` to see the current resident list. The underlying students and transaction tables retain history.
6. Restore DB is an optional administrator recovery feature. For a demonstration, use a new backup made by the updated app and a separate test schema with matching tables. Restore replaces the included tables' contents.

For a fresh build, enter your local MySQL connection details in the generated config/database.ini beside the executable. Keep your existing database and any student photos in your original installation.

Add, Edit and CSV import require semester 1–8 and a guardian name. A guardian phone is optional and must pass the phone check when supplied. Include the `semester` and `guardian_name` columns in CSV files. The student portal derives the B.E. year from the saved semester on every refresh. For an existing student with a missing or invalid semester, choose the correct semester in Edit student. No additional migration is needed for these fixes.

For an existing database, open the hostel schema in MySQL Workbench and run
`database/migrations/2026_12_01_one_active_room.sql`. The first query lists students
with multiple ACTIVE allocations. In Allocations, check the student's actual room,
vacate only the extra active allocations, then rerun the script. Fresh databases
already include the unique constraint. Vacated rows remain available as history.

Sign-in uses username and password, including for accounts that previously enabled an
authenticator. The separate one-time password recovery feature is available through Forgot password.

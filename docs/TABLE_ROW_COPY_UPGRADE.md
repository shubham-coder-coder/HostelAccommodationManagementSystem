# Table Row Copy Upgrade

All data tables now provide a right-click **Copy selected row** action. It copies visible column values as tab-separated text, so the row can be pasted into a spreadsheet or document. Hidden internal ID columns are excluded.

## Manual test
1. Launch the application and load any table.
2. Right-click a populated row and choose **Copy selected row**.
3. Paste into a text editor or spreadsheet and verify visible fields are separated into columns.
4. Confirm hidden ID columns are not copied.

This UI-only feature does not modify the database. Compilation and runtime testing are still required in the configured Qt/MySQL environment.

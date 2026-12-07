# Check local database configuration

Run `tools\\check_database_config_windows.bat` from the extracted project. If `config/database.ini` is missing, it copies `database.example.ini` and exits so you can edit the local password before checking again.

The checker verifies that host, port, database, username, and password are present and that the port is in range. It never prints the password. It does **not** connect to MySQL, verify the password, or validate table compatibility; use the app's **Test MySQL connection** button for the connection check.

Keep `config/database.ini` private and never send it in a screenshot or upload. The checker has not been executed on the target Windows machine.

# Database credential and configuration audit

This upgrade hardens the configuration guidance without changing your local password or database schema.

- The app reads `config/database.ini` next to the executable (unless an explicit path is supplied).
- Keep that local file private and do not send it in screenshots or ZIPs.
- Use `config/database.example.ini` as a template, replacing the example password locally.
- Use a dedicated least-privilege MySQL application account; do not use `root`.
- Avoid logging or pasting the password in error reports.
- After changing credentials, use the application's **Test MySQL connection** action.

This is a documentation/configuration-safety upgrade only. It does not add login or role-based permissions to the application. Those remain a separate roadmap item. Build and live database verification are pending.

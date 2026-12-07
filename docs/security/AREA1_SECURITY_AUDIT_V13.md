# Area 1 Security Audit — v13

## Change in this increment

- Authentication responses now use the same `Invalid username or password.` message when the account lookup succeeds but no username is found, matching the incorrect-password response. This reduces account enumeration through the login form.
- Database/repository lookup failures return a separate generic availability message; SQL details are not exposed to the login UI.
- The username lookup remains a prepared statement against the canonical `app_users` table.

## Manual verification

1. Submit a username that does not exist and a non-empty password. Confirm the message is `Invalid username or password.`
2. Submit an existing active username with an incorrect password. Confirm the same message appears.
3. Simulate a database connection/schema failure. Confirm the UI shows only the generic availability message and no SQL state, table, or column names.
4. Confirm failed-password attempts still increment the counter and eventually trigger the existing lockout policy.

## Remaining Area 1 work

- Review all service and legacy UI entry points to ensure authorization is enforced at the service boundary, not only in UI guards.
- Ensure session revalidation is invoked before all sensitive operations, not just the flows currently calling it.
- Run the automated authorization suite and verify behavior against the actual MySQL schema.

## Verification status

Source-level change and ZIP packaging only. Build and runtime tests have not been run in this environment.

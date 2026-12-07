# Login experience and account security

The login dialog now includes password visibility, username-only remembering, an indeterminate sign-in progress bar, red error states, version/build details, English/Hindi login labels, and keyboard focus styling. The password is never written to `QSettings`.

## Recovery and lockout

“Forgot password?” and “Need help?” direct users to the hostel administrator. The administrator can reset passwords, activate accounts, and unlock accounts from **Manage users**. Password recovery is administrator-mediated; no unverified email reset flow is offered.

The existing database-backed protection locks an account for 15 minutes after five failed password or MFA attempts. The dialog now tells users about the lock and approximate remaining time. The application currently uses account lockout as its bot-protection control; it does not call an external CAPTCHA provider.

## Multi-factor authentication

For an existing database, run `database/migrations/2026_10_21_app_users_mfa.sql` once after `app_users` exists. Fresh databases created from `database/schema.sql` or `database/app_users_auth_foundation_additive.sql` include the MFA fields.

Sign in as ADMIN, open **Manage users**, select an account, and choose **Set up / remove MFA**. The setup dialog displays a TOTP secret for the account holder to add to an authenticator app. The account holder must provide a current six-digit code before the secret is saved and MFA is enabled. To remove MFA, use the same button and confirm. Protect the displayed setup secret and the database according to the deployment’s access policy.

## Localized login

The login language picker currently supports English and Hindi and saves the selection in the current Windows user's application settings. It changes login labels and common login messages; the rest of the application remains in English.

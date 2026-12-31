# Privacy Policy for CheckD

**Last updated:** December 31, 2026

CheckD ("the Application") is an open-source desktop task and todo manager developed by Kumar (`https://github.com/kumararajakt/checkd`). Your privacy is important to us. This Privacy Policy explains how CheckD handles your information.

## 1. Information We Access

CheckD can be used completely offline without any account. If you choose to enable **Google Sync**, CheckD uses Google OAuth 2.0 to request access to the following scopes:

- **Google Calendar (`https://www.googleapis.com/auth/calendar`)**: Used to create, read, update, and delete task/event entries in your Google Calendar so your lists and tasks stay synchronized across devices.
- **Email Address (`https://www.googleapis.com/auth/userinfo.email`)**: Used solely to display which Google account is currently signed in within the Application's settings.

## 2. How Your Data Is Stored and Used

- **Local Storage**: Your tasks, lists, and preferences are stored locally on your device in the Application's local SQLite database and configuration files. When Google Sync is enabled, short-lived OAuth access tokens are kept in memory only, and long-lived refresh credentials are stored in your operating system's secret keyring (`org.freedesktop.secrets`, such as GNOME Keyring or KWallet).
- **Direct Communication**: When Google Sync is enabled, CheckD communicates directly between your device and Google's official APIs (`oauth2.googleapis.com` and `www.googleapis.com/calendar/v3`).
- **No Developer Servers or Third-Party Sharing**: CheckD does **not** operate any backend servers, analytics, telemetry, or tracking. The developer does not collect, access, store, sell, or share your personal data or Google user data with any third parties.

## 3. Google API Services User Data Policy

CheckD's use and transfer to any other app of information received from Google APIs will adhere to the [Google API Services User Data Policy](https://developers.google.com/terms/api-data-policy), including the Limited Use requirements.

## 4. Data Retention and Revoking Access

- You can disconnect your Google account at any time from CheckD's **Google Sync** settings page, which removes stored OAuth tokens from your device.
- You can also revoke CheckD's access at any time from your [Google Account Permissions](https://myaccount.google.com/permissions) page.
- You can delete all local data by removing the Application's local data directory on your device.

## 5. Contact

If you have any questions about this Privacy Policy, please open an issue at [https://github.com/kumararajakt/checkd/issues](https://github.com/kumararajakt/checkd/issues).

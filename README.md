# CheckD

A fast, lightweight, offline-first desktop task and todo manager built with Qt 6 and KDE Kirigami.

![CheckD Main Window](screenshots/mainwindow.png)

## Features

- **Color-Coded Lists** — Organize tasks into custom, color-coded lists in the sidebar with inline renaming and reordering.
- **Due Dates & Overdue Indicators** — Set due dates and times with clear overdue badges on both tasks and sidebar lists.
- **Repeating Schedules** — Support for recurring tasks (daily, weekly on selected days, monthly, and custom intervals).
- **Desktop Notifications & System Tray** — Native desktop notifications for due/overdue tasks and quick show/hide tray integration.
- **Offline-First Storage** — Local SQLite storage via `AsyncSql` for instant startup and reliable offline use.
- **Optional Google Calendar Sync** — Connect your Google account via OAuth 2.0 to synchronize tasks across devices.

## Screenshots

| Task Management | Settings & Sync |
| :---: | :---: |
| ![Task Management](screenshots/mainwindow_2.png) | ![Settings & Sync](screenshots/settings.png) |

## Installation

Pre-built **Flatpak** (`.flatpak`) and **AppImage** (`CheckD-x86_64.AppImage`) packages are available on the [GitHub Releases](https://github.com/kumararajakt/checkd/releases) page.

### AppImage

```bash
chmod +x CheckD-x86_64.AppImage
./CheckD-x86_64.AppImage
```

### Flatpak

```bash
flatpak install --user com.kumar.checkd.flatpak
flatpak run com.kumar.checkd
```

## Building from Source

### Dependencies

- CMake (>= 3.20) & Ninja
- Extra CMake Modules (ECM >= 6.0.0)
- Qt 6 (`Core`, `Quick`, `Test`, `Gui`, `QuickControls2`, `Widgets`, `Sql`, `Network`)
- KDE Frameworks 6 (`Kirigami`, `I18n`, `CoreAddons`, `QQC2DesktopStyle`, `IconThemes`, `StatusNotifierItem`, `Notifications`)
- Kirigami Addons (`org.kde.kirigamiaddons.settings`, `org.kde.kirigamiaddons.formcard`)

### Build & Test

```bash
git clone --recursive https://github.com/kumararajakt/checkd.git
cd checkd

cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

To run the application:

```bash
./build/bin/checkd
```

*(Optional)* To enable Google Calendar Sync in a local build, provide `CLIENT_ID` and `CLIENT_SECRET` in a `.env` file in the repository root or pass `GOOGLE_CLIENT_ID` / `GOOGLE_CLIENT_SECRET` in the environment before configuring CMake.

## Privacy & License

- **Privacy Policy:** See [PRIVACY.md](PRIVACY.md).
- **License:** Licensed under the [GNU General Public License v3.0 or later (GPL-3.0-or-later)](LICENSE).

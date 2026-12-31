# CheckD

A fast, lightweight, offline-first desktop task and todo manager built with Qt 6, with both a pure **Qt Quick** UI (default) and a **KDE Kirigami** UI.

![CheckD Main Window](screenshots/mainwindow.png)

## Features

- **Color-Coded Lists** — Organize tasks into custom, color-coded lists in the sidebar with inline renaming and reordering.
- **Due Dates & Overdue Indicators** — Set due dates and times with clear overdue badges on both tasks and sidebar lists.
- **Repeating Schedules** — Support for recurring tasks (daily, weekly on selected days, monthly, yearly, and custom intervals).
- **Desktop Notifications & System Tray** — Native desktop notifications for due/overdue tasks with quick completion actions and show/hide tray integration.
- **Offline-First Storage** — Local SQLite storage via `AsyncSql` for instant startup and reliable offline use.
- **Optional Google Calendar Sync** — Connect your Google account via OAuth 2.0 (PKCE) with system keyring token storage to synchronize tasks across devices.

## Screenshots

| Task Management | Settings & Sync |
| :---: | :---: |
| ![Task Management](screenshots/mainwindow_2.png) | ![Settings & Sync](screenshots/settings.png) |

## Installation

Pre-built **AppImage**, **Flatpak**, **Arch Linux** (`.pkg.tar.zst`), and **Debian** (`.deb`) packages for both the Qt and Kirigami variants are available on the [GitHub Releases](https://github.com/kumararajakt/checkd/releases) page.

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

### Debian / Ubuntu

```bash
sudo apt install ./checkd-debian-amd64.deb
```

### Arch Linux

```bash
sudo pacman -U checkd-archlinux-x86_64.pkg.tar.zst
```

## Building from Source

### Dependencies

#### Core (Qt Quick UI — default, `-DCHECKD_UI=QT`)

- CMake (>= 3.20) & Ninja
- Qt 6 (`Core`, `Quick`, `Test`, `Gui`, `QuickControls2`, `Widgets`, `Sql`, `Network`, `DBus`)

#### Additional (KDE Kirigami UI — `-DCHECKD_UI=KIRIGAMI`)

- Extra CMake Modules (ECM >= 6.0.0)
- KDE Frameworks 6 (`Kirigami`, `I18n`, `CoreAddons`, `QQC2DesktopStyle`, `IconThemes`, `StatusNotifierItem`, `Notifications`)
- Kirigami Addons (`org.kde.kirigamiaddons.settings`, `org.kde.kirigamiaddons.formcard`, `org.kde.kirigamiaddons.dateandtime`)

### Build & Test

```bash
git clone --recursive https://github.com/kumararajakt/checkd.git
cd checkd

# Qt Quick UI (default)
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCHECKD_UI=QT
# Or for KDE Kirigami UI:
# cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCHECKD_UI=KIRIGAMI

cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

To run the application:

```bash
./build/bin/checkd
```

*(Optional)* To enable Google Calendar Sync in a local build, copy [`env.example`](env.example) to `.env` and fill in `CLIENT_ID` and `CLIENT_SECRET` (or pass `GOOGLE_CLIENT_ID` / `GOOGLE_CLIENT_SECRET` in the environment before configuring CMake).

## Privacy & License

- **Privacy Policy:** See [PRIVACY.md](PRIVACY.md).
- **License:** Licensed under the [GNU General Public License v3.0 or later (GPL-3.0-or-later)](LICENSE).

![Phoenix Security · Endpoint utilities](docs/project-banner.svg)

# Phoenix Security App

Phoenix Security is a Windows desktop suite for on-demand malware scanning, local file and password storage, junk cleanup, and DNS configuration. It is built in C++17 with Qt Widgets and stores its data locally in SQLite.

[**Download for Windows x64**](https://github.com/Haider-Abbas-Official/Phoenix/releases/latest) · [Screenshots](#screenshots) · [Build from source](#technology-and-source)

## Quick start

1. Download **Phoenix-Security-Windows-x64.zip** from the [latest GitHub release](https://github.com/Haider-Abbas-Official/Phoenix/releases/latest).
2. Extract the whole archive into a folder you can write to.
3. Open `PHOENIX-SECURITY.exe`. Keep the executable, Qt libraries, and `ProgramFiles` together.

Phoenix creates its local settings and profile database on first launch. Windows may ask for administrator permission when applying DNS changes.

## Features

![Phoenix modules for antivirus, vault, cleanup, and DNS](docs/module-overview.svg)

| Module | What it does |
| --- | --- |
| Antivirus | Runs on-demand SHA-256 signature and heuristic scans, with progress, cancellation, and quarantine. |
| File vault | Encrypts files locally and lets you unlock them with your Phoenix profile. |
| Password manager | Stores credentials locally using Windows Data Protection and masks passwords in the list. |
| Junk cleaner | Analyzes temporary files and caches, shows the estimated space by category, and removes the categories you select. |
| DNS changer | Shows the DNS configuration for the selected adapter, applies IPv4 provider presets, and restores automatic DNS. |

The compact signature catalog contains 2,285,135 verified rows. The signature and cleanup catalogs are bundled with the app for local use.

## Screenshots

### Dashboard

![Phoenix Security Dashboard](docs/screenshots/dashboard.png)

### Module gallery

<a name="antivirus"></a>

| Antivirus | Vault |
| --- | --- |
| [![Antivirus scan options and results](docs/screenshots/antivirus.png)](docs/screenshots/antivirus.png) | [![File vault and password manager overview](docs/screenshots/vault.png)](docs/screenshots/vault.png) |
| **Junk cleaner** | **DNS settings** |
| [![Cleanup categories and space estimates](docs/screenshots/cleaner.png)](docs/screenshots/cleaner.png) | [![DNS adapter, presets, and actions](docs/screenshots/dns.png)](docs/screenshots/dns.png) |

## Technology and source

Open [PHOENIX-SECURITY.pro](PHOENIX-SECURITY.pro) in Qt Creator and select a **64-bit Windows Desktop Qt 6.10 MinGW** kit. Build and run the Release configuration. The qmake project copies both SQLite catalogs to the build's `ProgramFiles/DataFiles` directory.

The current project entry point is at the repository root. The `Source/` folder contains the earlier project.

Created by [Haider Abbas](https://github.com/Haider-Abbas-Official).

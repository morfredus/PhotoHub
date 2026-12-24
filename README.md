# PhotoHub

*Read in another language: **English** (this document) · [Français](README.fr.md).*

[![Version](https://img.shields.io/badge/version-0.27.1-blue)](CHANGELOG.md)
![C++](https://img.shields.io/badge/C%2B%2B-17-00599C?logo=cplusplus)
![Qt](https://img.shields.io/badge/Qt-6-41CD52?logo=qt)
![Build](https://img.shields.io/badge/CMake-3.21+-064F8C?logo=cmake)
![License](https://img.shields.io/badge/License-GPL--3.0--only-blue)

**PhotoHub is the desktop application of the photo domain.** It is a **pure client**
of morfPhoto: it never reads the photo files, never runs ExifTool, never touches
SQLite. It finds morfPhoto on the LAN by its morfBeacon **capability**
(`photo_index`) - no hard-coded address - and talks to its `/api/v1` HTTP contract.

## Overview

![PhotoHub main window (example data)](docs/pictures/interface.png)

*Illustration only: the selected morfPhoto source, the library statistics, and the
watched folders with their state (removable media, analytics exclusion). Values,
paths and hosts are **anonymized example data**.*

## Typical deployment architecture

```
Windows workstation                 Linux ARM64 (Raspberry Pi)
───────────────────                 ──────────────────────────
C:\Users\frede\Pictures\  ←── Samba/SMB ───→  /mnt/photos_<hostname>/   (read-only mount)
                                               morfPhoto       (indexer, HTTP API)
PhotoHub  ──────────────────── HTTP /api/v1 ──→ morfPhoto
```

- **Photos stay on Windows**, never moved or modified by morfPhoto.
- morfPhoto mounts the Samba share **read-only** and never writes to Windows folders.
- PhotoHub runs on Windows and uses a **path mapping** system
  (`File > Path mapping…`) to translate local Windows paths
  (`C:\Users\frede\Pictures\…`) into Linux mount paths (`/mnt/photos_<hostname>/…`)
  before sending them to morfPhoto's API.

## Setting up access (assistant)

morfPhoto indexes **paths local to the machine it runs on** (its `roots`). How you
expose the photos depends on where it runs. The **Network access assistant**
(`File > Network access assistant…`) starts from a choice of situation and adapts the
steps.

When morfPhoto runs on **another machine**, the assistant goes **step by step**: it
asks only for what the current step needs (folder, Windows authorisation, password)
and moves on only once the step is **verified** (server ready, share created,
credentials accepted, share mounted and visible in the API). On failure it explains the
cause in plain words and stays on the step. The "Manual mode…" button gives the old
copy-the-commands screen. When morfPhoto runs on **this PC**, the manual screen opens
directly. The assistant mounts the share by the **PC's name** (the IP address is only a fallback) and PhotoHub shows a **"Reconfigure access..." banner** when a source becomes unreachable (PC off, address changed). The three cases:

- **A Linux server (Raspberry Pi or other), photos shared from this PC.** It creates the
  **read-only Windows share** in one click (UAC prompt) and **sends the config**
  to morfPhoto, which mounts `//IP/share` under `/mnt/photos_<hostname>` with a
  dedicated credentials file. It also still generates the equivalent server
  commands (PC name, IP, account, share name auto-detected).
- **This Windows PC (morfPhoto and photos on the same machine).** No share, no mount:
  the assistant gives the `roots` block for `morfphoto.json` with the local folder
  (forward slashes). No path mapping is needed then.
- **Another Windows PC, photos shared from this PC.** It creates the share here, then
  gives the **UNC root** (`//PC-NAME/share`) to declare in the morfPhoto machine's
  `roots` - no mount. The account running the morfPhoto service must have access to the
  share.

For the SMB-from-Linux cases, type the **Windows username of this machine**
(not the Microsoft email) and the matching password:

- **local account**: Windows session password;
- **Microsoft-linked account**: password of the associated Microsoft account.

A PIN, Windows Hello, fingerprint, face or a passkey does not work for network
access. Windows rejects an empty password. You do not need a dedicated local
account. Problems, SMB status codes (`STATUS_ACCOUNT_LOCKED_OUT`, …) and the
validated layout (several Windows PhotoHub clients, one morfPhoto on the Pi)
are documented in the morfSystem notice
[PHOTOS-SOURCES-RESEAU](https://github.com/morfredus/morfSystem/blob/main/docs/PHOTOS-SOURCES-RESEAU.md).
The share stays **read-only**. In every case **exiftool**
must be installed on the morfPhoto machine (otherwise files are indexed but EXIF
metadata stays empty).

While indexing, PhotoHub shows one status line and a percentage bar. The pass
breakdown (known, added, errors) comes back when the bar disappears, as a summary.

## What it does

- **Discovers morfPhoto** by capability on the local network (UDP heartbeats).
- **Window layout**: the library figures sit on top, the indexing block at the bottom, and two tabs in between, **Sidecars** (shown only when morfPhoto reads the library) and **Watched folders**. Every table column resizes with the mouse, and a double click on a column separator fits the column to its content. A **Quit** button sits at the top right.
- **Manages the watched folders**: declare a folder, enable/disable it, remove it
  (a soft retire that preserves history - files are marked missing, never deleted).
- **Cleans up the catalogue** ("Dossiers" menu): purge the folders that are no longer
  watched or have disappeared from the disk, delete data, list the unreadable files.
  The photos on the disk are never touched.
- **Drives indexing**: trigger an incremental or full pass and follow its state.
- **Qualifies photographic days** ("Contextes photographiques…" button): declares,
  per directory, a **context** (session conditions) and a dominant **subject**, two
  separate dimensions. Saved to a `.morfphoto.json` next to the photos (written by
  morfPhoto). Distinguishes days never examined, left `INCONNU`, or whose file is
  invalid. Progressive qualification. A **preview** of a few photos from the folder
  (thumbnails served by morfPhoto) helps you see what the folder holds before choosing.
- **Shows the library at a glance**: photos present, cameras, lenses, active
  folders, missing files, and the result of the last indexing pass.
- **Path mapping** (`File > Path mapping…`): automatically translates Windows paths
  into Linux server paths. Configured once, persisted in Windows preferences
  (registry).
- **Network access assistant** (`File > Network access assistant…`): creates the
  read-only Windows share and generates the Pi mount commands (see the dedicated
  section above).
- **Sidecars panel**: when morfPhoto reads the photo library (0.19.0 and later, option
  `sidecars.providers`), a panel lists which programs left sidecars and on how many photos
  (darktable, generic XMP, XMP embedded in the image), plus the photos without a sidecar and the
  unreadable sidecars. The unreadable count is a link: it opens the list (morfPhoto 0.25.0 and later), where a double click shows the file in the file manager and a right click copies the local or server path (the local path comes from the path mappings). It only shows; exploring ratings, labels and keywords is the job of
  morfAnalytics. Without the library the panel explains how to turn it on, and an older morfPhoto
  hides it.
- **API key**: when a morfPhoto requires one (`api_key`), PhotoHub asks for it once
  and keeps it encrypted on the Windows account (`File > morfPhoto API key...`).
- **Optional enrichment**: if a service announces the `photo_analytics` capability
  (morfAnalytics), a button opens its advanced Photo analysis. No hard dependency:
  PhotoHub works fully on its own.

morfPhoto refuses (403) any folder outside the allowed roots declared in its own
configuration; PhotoHub simply surfaces that message.

## Build

Needs **Qt 6** (Widgets, Network). No other dependency.

```sh
cmake --preset mingw        # or linux / linux-arm64
cmake --build --preset mingw
```

## Run

```sh
./build-mingw/PhotoHub.exe   # Windows ; ./build/PhotoHub on Linux
```

Start it on a network where a morfPhoto instance is announcing itself, and it
appears in the source list automatically.

## Continuous integration

GitHub Actions workflows live in `.github/workflows/` (generated by the morfTools script
`gen-ci-workflows.py`):

- **`ci.yml`**: on every push to a branch (so on the merge into `main`), on a `v*` tag whose
  commit has no successful run yet, and on pull requests from forks, builds and runs the tests on
  Windows (MSYS2 UCRT64). Documentation-only changes skip it and an outdated run is cancelled by a
  newer commit.
- **`packages.yml`**: on the same triggers or a manual run (*Actions > Packages > Run
  workflow*), builds the Windows packages. Packages are workflow artifacts kept 14 days; releases are
  published by the morfSystem tooling, which downloads the packages of the run of the released
  commit and never builds them locally.

## License

GPL-3.0-only - © 2026 morfredus (Frédéric Biron).

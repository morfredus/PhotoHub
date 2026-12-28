# Journal des versions - PhotoHub

Le format s'inspire de [Keep a Changelog](https://keepachangelog.com/fr/1.1.0/)
et du [versionnage sémantique](https://semver.org/lang/fr/).

## [0.27.2] - 2026-12-26

### Changed

- morfUpdate vendored 0.12.0: the "new version" window is now in French, with a "Download for my system" button.

## [0.27.1] - 2026-12-24

### Changed

- morfBeacon vendored 0.9.0: when the preferred `/status` port is taken, the application
  listens on the first free one and announces it.

## [0.27.0] - 2026-12-23

### Added

- **A "Dossiers" menu**, with what the Sillage engine now offers (morfPhoto 0.31.0):
  - **Purger les dossiers non surveillés…** erases from morfPhoto the data of every folder that is no longer watched, then offers the folders that have disappeared from the disk, one confirmation each. The photos on the disk are not touched.
  - **Fichiers illisibles…** lists the files that could not be read, with their local path (open, copy).
  - **Supprimer des données…**, and **Dossiers retirés…**, moved from the "Fichier" menu.
- The removed folders window can erase the data of one folder.

## [0.26.0] - 2026-12-20

### Added

- **"Fréquence…" button** in the Indexation box: changes how often morfPhoto indexes by itself (every 15 min, 30 min, hour, 6 hours, day, a custom number of minutes), switches it off, or goes back to the value of the server configuration. morfPhoto keeps the setting in its own state folder, so it works on any system it runs on (morfPhoto 0.30.0).

## [0.25.0] - 2026-12-20

### Added

- Indexing panel: the time left, as in the Sillage application ("about 4 min left"). morfPhoto computes it from the pace of the last minute and sends it in `/api/v1/index/status` (`progress.eta_seconds`); nothing is shown at the start, while the pace is unknown. The panel also names the phase when it is not the reading itself (counting the photos, reading the sidecars).
- Indexing panel: a warning line when morfPhoto reports that the catalogue was read with fewer details than the engine reads now (`needs_reindex`), proposing the full reindex. It disappears once a full pass has run.

## [0.24.1] - 2026-12-11

### Added

- Watched folders tab: when the library reports unreadable sidecars, an alert line at the top ("N unreadable sidecars: see the Sidecars tab") shows up; a click opens the Sidecars tab. It hides when there is no problem or when the library is off.

### Fixed

- The Sidecars tab appearing (once morfPhoto reports the library) no longer steals the selection from the tab the user is on.

## [0.24.0] - 2026-12-11

### Changed

- The window is organised in two tabs, **Sidecars** and **Watched folders**, both selectable at once; the Sidecars tab only appears when morfPhoto reads the library. The library figures stay at the top and the indexing block at the bottom of the window. The tab content absorbs the missing height on a low screen, so nothing overlaps any more; this replaces the scroll area of 0.23.1.
- Table columns (providers, watched folders) resize with the mouse; a double click on a column separator fits the column to its content (native Qt behaviour in interactive mode). The last column takes the remaining width.

### Added

- A **Quit** button at the top right of the menu bar, drawn like the one of Ant Renamer Qt (door post in the text colour, red arrow, red frame on hover). The icon is drawn in code and follows the light or dark theme.

## [0.23.1] - 2026-12-11

### Fixed

- Main window: the content now sits in a scroll area. On a low screen (laptop, 125% scaling) the window cannot reach the height all the blocks ask for, and the layout squeezed them below their minimum height, so the footer of the Sidecars panel overlapped its table. The window can now be lower than its content and scrolls instead; the folders table keeps a usable minimum height.
- Unreadable sidecars window: when the list is unavailable, the message now says plainly that PhotoHub is up to date but the connected morfPhoto service must be updated to 0.25.0 or later, instead of a vague "list unavailable". An empty list and a failed request are now told apart.

## [0.23.0] - 2026-12-11

### Added

- The "unreadable sidecars" warning of the Sidecars panel is now a link. It opens a window listing every unreadable sidecar with its local path. Double click shows the file in the file manager (Explorer with the file selected on Windows, the containing folder via the default file manager on Linux); right click copies the local or the server path, or opens it. Requires morfPhoto 0.25.0 or later.
- The local path is derived from the path mappings (reverse of the local-to-server mapping, most specific root first, folder boundary respected, native separators). Without a mapping, the server path is shown as is and a hint points to the mapping dialog. Covered by native tests.

 - 2026-12-11

### Fixed

- Sidecars panel: the providers table was sized too short (default row height, header not yet laid out), so its last row slid under the footer line ("X without sidecar / Y unreadable sidecars"). The height is now computed from the real row heights and the header size hint.

## [0.22.8] - 2026-12-10

### Changed

- Indexing progress now shows a numeric counter "X / N photos processed" (N prefixed with "~" while the total is not final), so the last slow files over the network no longer look like a freeze at 99%.

## [0.22.7] - 2026-12-10

### Fixed

- Watched folders table: columns are now resizable with the mouse, and the "State" column no longer gets truncated (explicit initial widths, last column stretches).
- Status bar: the "Searching for morfPhoto on the network..." message is cleared once a morfPhoto is connected.

## [0.22.6] - 2026-12-07

### Fixed

- CI workflows regenerated: they now run on a push to any branch (dev, feature, merge into main) and on a v* tag whose commit has no successful run yet, and the packages of a release are downloaded from that run, never built locally.

## [0.22.5] - 2026-12-07

### Changed

- Windows local builds put the executable, its DLLs and the tests in `<build>/app` (same layout as Ant Renamer Qt and LanAtlas). `package-win.ps1` and the CI workflows read from there.
- The `qoffscreen` Qt plugin is copied to `<build>/app/platforms` at build time so offscreen tests run without a modal "no platform plugin" dialog.

## [0.22.4] - 2026-12-01

### Changed

- Comments and documentation no longer name the former sandbox folder `01-Travail` (renamed in the workspace): the examples now say "the sandbox folder". No code change.

## [0.22.3] - 2026-11-29

### Changed

- Vendored morfUpdate resynchronised to 0.11.0 (version file only; no behaviour change).

## [0.22.2] - 2026-11-27

### Changed

- The Sidecars panel names the new `lightcraft` provider of morfPhoto 0.23.0 "Lightcraft (drapeau)".

## [0.22.1] - 2026-11-27

### Changed

- The Sidecars panel names the new `dxo` provider of morfPhoto 0.22.0 "DxO PhotoLab".

## [0.22.0] - 2026-11-27

### Added

- "Sidecars" panel in the main window, fed by the photo library of morfPhoto 0.19.0 (`library` block of the index status, refreshed with the rest, and the `/library/sidecars` report asked once per selected source and at the end of each indexing pass). It lists the software that left sidecars (darktable, generic XMP, XMP embedded in the image) with their photo counts, the photos without a sidecar and the unreadable sidecars. It does no analysis: exploring ratings, labels and keywords stays with morfAnalytics. When the library is off the panel explains how to turn it on; a morfPhoto without the `library` block hides it.

### Changed

- The main window opens a little taller (780 px) to make room for the panel.

## [0.21.0] - 2026-11-27

### Added

- API key for a morfPhoto that requires one (morfPhoto 0.18.0, `api_key`). PhotoHub sends it as `Authorization: Bearer` on every API request, including thumbnails. On a `401` it asks for the key once per selected source; **File > morfPhoto API key...** changes or forgets it. The key is stored per server, encrypted with Windows DPAPI (readable only by the current Windows account, never in clear text in the registry). On other systems it falls back to the user's preferences in clear text. Without a key nothing changes.

## [0.20.1] - 2026-11-26

### Fixed

- Vendored morfUpdate resynchronised to 0.10.1 (version file only; no behaviour change).

## [0.20.0] - 2026-11-26

### Added

- GitHub Actions CI (`.github/workflows/ci.yml`): build and `ctest` on Windows (MSYS2 UCRT64) for every pull request and push to `main`/`dev`. `packages.yml` builds the Windows packages as workflow artifacts on every push to `main`; `package-all.py` (morfTools) takes them for the released commit and builds locally only what is missing. Each target declares its artifact in `morfproject.json` (`package.ci`). Workflows are generated by morfTools `scripts/gen-ci-workflows.py`.

### Changed

- Vendored morfUpdate resynchronised to 0.10.0 (version file only; no behaviour change).

## [0.19.2] - 2026-11-18

### Fixed

- Windows build: the DLLs deployed next to the executable now always match the compiler in use. `deploy-mingw.sh` receives the compiler's `bin` folder and replaces any DLL already present that exists there and differs; `windeployqt` runs with `--force`. Both used to keep a DLL whose timestamp was newer, so a build folder compiled with one MSYS2 environment and then another kept the runtime DLLs of the first (a `libstdc++-6.dll` from `ucrt64` next to an executable built with `mingw64`: "entry point not found" at start).

## [0.19.1] - 2026-11-17

### Changed

- Vendored morfDeploy resynchronised to 0.22.0: on Windows, the build libraries are recognised under MSYS2 (UCRT64) and verified with pacman instead of reported as "no package for this platform".
- Vendored morfUpdate resynchronised to 0.9.3 (no behaviour change).
- Windows build: `deploy-mingw.sh` copies the DLLs from `/ucrt64/bin` (MSYS2 `UCRT64` replaces the deprecated `MINGW64`; `/mingw64/bin` is still accepted).

## [0.19.0] - 2026-11-10

### Added

- **Windows installer** (`PhotoHub-<version>-win64-setup.exe`, Inno Setup 6, English and French): per-user install by default (no administrator rights), Start menu entry, optional desktop shortcut, uninstaller. User data is kept on uninstall unless the question is answered with Yes. The ZIP is still published. New `windows-x86_64-installer` target in `morfproject.json`.
- `.github/FUNDING.yml` (GitHub Sponsors button).

## [0.18.4] - 2026-11-10

### Changed

- Vendored morfUpdate resynchronised to 0.9.2: on Windows the update dialog now offers the installer (`*-setup.exe`) before the portable ZIP.

## [0.18.3] - 2026-11-10

### Changed

- Vendored morfUpdate resynchronised to 0.9.1: the update dialog and its messages now have English source texts and go through the `morfupdate` translation context. Until a catalog provides that context, they appear in English instead of French.

## [0.18.2] - 2026-11-07

### Fixed

- Network callbacks no longer outlive the dialog that issued them: `MorfPhotoClient` calls accept an optional context object (guarded by `QPointer`), used by the context dialog and the network access assistant; `~ContextDialog` invalidates pending preview responses.
- Polling in `reindexAndWait` and `confirmSourceRoot` is now a chained single-shot with one request in flight: no more `stop()` on a deleted timer and no double callback.

### Security

- The elevated PowerShell share script is written with `QTemporaryFile` (random name, owner-only) instead of a fixed file name in the temp folder, deletes itself, and its path is quoted (apostrophes doubled).

### Added

- ctest target `ph_test_pure` for the PowerShell quoting helper.

## [0.18.1] - 2026-11-07

### Changed

- Resync the vendored morfUpdate core to 0.9.0: loopback health URL parsed with `QUrl`, `Host` and `Origin` checks on the local API, downgrade refused unless explicitly allowed, subprocess timeouts and a minimal environment, archives with links refused. Update checks are unchanged.

## [0.18.0] - 2026-11-02

### Changed

- **The network access assistant mounts by hostname first**: the server is asked to mount
  `//<pc name>/share`, and only falls back to the PC's IP address when it cannot reach that
  name. A name survives a DHCP change of address; an IP in `fstab` did not (the cause of a
  silent mount failure). The last page says which of the two was used.
- The assistant's first page advises reserving a fixed address (DHCP reservation) in the box
  for this PC and the morfPhoto server.

### Added

- **"Reconfigure access" banner**: PhotoHub reads `reachable` from morfPhoto (>= 0.15.0) on
  connection and every 5 minutes. When a pushed source is unreachable it says so; for this
  PC's own source it also says whether the recorded address differs from the current one and
  offers a button that reopens the assistant.

## [0.17.0] - 2026-11-01

### Changed

- **Network access assistant is now a step-by-step wizard** (new `NetworkAccessWizard`) for a
  morfPhoto running on another machine. Each page asks only what it needs and advances only
  once its action is verified: server ready, Windows share created, credentials accepted and
  share mounted, root confirmed by the API. A failed mount keeps the user on the step with a
  plain-language reason (wrong password, locked account, unreachable PC, share not found...)
  and clears the password field when it is the cause. The old screen stays reachable through
  "Manual mode...", and opens directly when morfPhoto runs on this PC.

### Fixed

- **"Create the share" was silent**: the elevated PowerShell was fire-and-forget, so its
  window showed nothing and PhotoHub never learned the outcome. The script now logs progress
  to a file that the wizard reads live, and a refused UAC prompt or a failure is reported.

## [0.16.14] - 2026-10-15

### Changed

- Resync the vendored morfBeacon (0.8.0): `/status` can now carry the generic `activity/1`
  object (no behaviour change for this project).

## [0.16.13] - 2026-10-10

### Changed

- Resync the vendored morfUpdate (0.8.6).

## [0.16.12] - 2026-10-10

### Changed

- Resync the vendored morfDeploy (0.21.2): `config push` skips identical files.
- Resync the vendored morfUpdate (0.8.5).

## [0.16.11] - 2026-10-10

### Changed

- Resync the vendored morfUpdate (0.8.4).

## [0.16.10] - 2026-10-10

### Changed

- Resync the vendored morfDeploy (0.21.1): `install`/`update` now copy `VERSION` next to the binary.

## [0.16.9] - 2026-09-29

### Changed

- **Vendored morfDeploy 0.21.0.** An update now brings the installed config fully up
  to the example: new keys also reach modules already present (matched by `id`),
  documentation comments follow the example, and keys a version declares in
  `removed_keys` (service.json) are deleted after a backup.

## [0.16.8] - 2026-09-27

### Fixed

- **`scripts/sync-morf.sh` / `.ps1` no longer resynced morfBeacon.** Their header
  still said PhotoHub embedded only morfUpdate, although it vendors morfBeacon since
  it announces its presence; `morf doctor` then reported a drift the script could
  not repair. The shell script is now the parc's generic one (beacon, update,
  morfdeploy) and the PowerShell one syncs beacon and update.

### Changed

- Re-vendored morfBeacon to 0.7.2 (documentation-only release; `include/` and
  `src/` unchanged).
- Re-vendored morfUpdate to 0.8.2 (vendoring-only release; `include/` and
  `src/` unchanged).

## [0.16.7] - 2026-09-27

### Changed

- Re-vendored morfDeploy to 0.20.7 (dead-code removal and punctuation only; no
  behaviour change).

## [0.16.6] - 2026-09-27

### Changed

- Re-vendored morfUpdate to 0.8.1 (documentation-only release; clears the
  `morf doctor` vendored-copy drift).
- Em dashes replaced by `-` in the project's own files (UI texts included).

## [0.16.5] - 2026-09-10

### Changed

- Resynced vendored morfUpdate to 0.8.0 (opt-in self-update, stage 2). No behaviour
  change in this application: the affected code is the update agent, which desktop
  apps do not run.

## [0.16.4] - 2026-09-10

### Changed

- Resynced vendored morfUpdate to 0.7.0 (self-update state contract, stage 1, plus
  a Windows journal-rewrite fix). No behaviour change in this application: the
  affected code is the update agent, which desktop apps do not run.

## [0.16.3] - 2026-09-10

### Fixed - update dialog offered the checksums file instead of the binary

- Resynced vendored morfUpdate to 0.6.0. The "Check for updates" dialog now picks
  the release asset matching the running OS and CPU architecture (the Windows
  `.zip`, the arch-matched Linux `.deb`/`.AppImage`) instead of the first asset,
  which was often `checksums.sha256`. No API change.

## [0.16.2] - 2026-09-07

### Changed

- **Resync vendored morfBeacon to 0.7.1.** Picks up the async `/status` reply fix:
  the beacon status server no longer blocks the event loop draining a reply to a
  slow client, so the heartbeat can no longer be starved (which produced false
  "service down" alerts across the parc). No API change.

## [0.16.1] - 2026-09-06

### Changed

- **The folder preview now shows a representative sample.** It asks morfPhoto for a
  spread, RAW/JPEG-deduplicated sample (`&sample=N`) instead of the first N photos
  (`&page_size=N`). The first photos of a folder often follow one another - the same
  shot's RAW and JPEG, or a burst - which made the preview repetitive and
  unrepresentative. The sampling itself lives in morfPhoto (0.14.0).

## [0.16.0] - 2026-09-05

### Changed

- **The network assistant now generates share commands that match the "Source
  qualifiable" choice.** Previously it always produced a read-only share
  (`net share … /GRANT:<user>,READ … "lecture seule"`, and `New-SmbShare -ReadAccess`),
  which made qualification impossible even after checking the box. When the source is
  qualifiable, the assistant now:
  - the manual `net share` line grants `CHANGE` (and its comment notes it must run in an
    elevated prompt - the cause of the "erreur système 5" when run un-elevated);
  - the one-click "Créer le partage" elevated script grants `Change` (or creates the
    share with `-ChangeAccess`) and also grants NTFS `Modify` to the account (share and
    NTFS rights are ANDed; both must allow writes);
  - the manual Linux step-2 mount and fstab lines use `rw` instead of `ro`.
  Read-only remains the default when the box is unchecked (archives). The commands
  update live when the checkbox is toggled.

## [0.15.0] - 2026-09-05

### Added

- **"Source qualifiable" option in the network assistant.** When sending a source
  config to morfPhoto, a checkbox (on by default) requests a read/write mount so
  morfPhoto can write the `.morfphoto.json` context sidecar beside the photos - it
  writes only that sidecar, never the photos. Unchecking it keeps an archive mounted
  read-only (not qualifiable). Without this, qualification failed with a read-only
  filesystem error, since sources were always mounted read-only. `pushSource` now
  sends the `writable` flag; a source that is mounted read/write but whose Windows
  share denies writes now reports a clear error at push time (write probe on the
  server) rather than only when a context save later fails.

## [0.14.0] - 2026-09-05

### Added

- **Re-index from the context screen.** A "Réindexer (incrémental)" button on the
  qualification screen asks morfPhoto for an incremental pass and reloads the list once
  it finishes, so the "add days -> index -> qualify" loop no longer means leaving the
  window. The client waits for the pass to actually complete before refreshing: it
  records the last run id, triggers the pass (accepting 202, and 409 when one is already
  running), then polls `GET /api/v1/index/status` until the service is idle with a new
  run id (a pass always writes a run row, even an empty one, so a rising id is a reliable
  end signal), with a ~10 min safety cap for slow SMB sources. The controls are locked
  for the duration and a progress message is shown.

## [0.13.0] - 2026-09-05

### Fixed

- **Folder preview now works.** The preview shipped in 0.12.0 never actually loaded a
  thumbnail: the request URL was built with chained `QString::arg()`, and the
  percent-encoded directory (full of `%2F` for each `/`) collided with the `%2`
  place marker of the second argument. `arg(limit)` rewrote every `%2F` into `<limit>F`
  (`%2Fmnt` -> `6Fmnt`), so morfPhoto received a corrupted path, matched no photo, and
  the panel always showed "Aucun aperçu". The query is now assembled by plain
  concatenation, leaving the encoded path untouched. The server side was healthy
  throughout (`GET /api/v1/photos?directory=…` and `GET /api/v1/thumbnail` both return
  correctly).

### Added

- **Sortable context table.** The qualification table can now be sorted by clicking any
  header - date (folder name), photo count, context, subject or status. Sorting was
  previously frozen. The photo count sorts numerically (125 > 2), not as text. The
  default sort is by date **descending**, so the most recent days rise to the top: newly
  indexed folders are found and qualified straight away instead of being buried at the
  bottom of a long list. Row lookups (selection, save, advance) key on the directory
  rather than a fixed row index, so they stay correct across any sort order.

### Notes

- Incremental indexing was investigated and confirmed working: on the reference host all
  subfolders of a recent year, including the newest day, are indexed with photo counts
  matching disk exactly, and the last incremental pass added several hundred new files.
  New folders appearing "missing" in the context screen was the frozen ascending sort
  hiding recent days at the bottom of the list - addressed by the sort default above.
- arm64 packages cross-compiled from WSL install and run correctly, verified on the Pi.

## [0.12.0] - 2026-09-02

### Added

- **Folder preview** in the context qualification screen: selecting a day shows a few
  thumbnails from that folder, so you can see what it actually contains before choosing
  the context. Thumbnails are served by morfPhoto (`GET /api/v1/thumbnail`, embedded
  preview via exiftool, JPEG and RAW) after fetching a sample of the folder's files
  (`GET /api/v1/photos?directory=…`). PhotoHub stays a pure client - it never reads the
  photo files itself, so the preview also works when morfPhoto and the photos live on
  another machine. Stale async responses are dropped when the folder changes.

## [0.11.0] - 2026-09-02

### Added

- **Photographic context screen** (contract `morfphoto-context/2`). A new
  "Contextes photographiques…" window lists the photo directories of the selected
  morfPhoto (`GET /api/v1/contexts`) with a filter for unqualified / qualified /
  invalid days. Each day is qualified through two **separate** drop-downs, Contexte
  (7 values) and Sujet (6 values), plus optional motif and description, and saved via
  `PUT /api/v1/context` (morfPhoto stays the sole writer of `.morfphoto.json`).
  Previous/Next buttons enable progressive qualification. The three states stay
  visually distinct: never examined (unqualified), examined but left INCONNU
  (qualified), and broken file (invalid).

## [0.10.14] - 2026-08-25

### Modifié

- Resynchronisation de la copie vendorée de morfUpdate vers 0.4.8 (stratégie d'installation `source-bundle` ajoutée au moteur ; aucun changement fonctionnel côté cette application).

## [0.10.13] - 2026-08-24

### Ajouté

- Section « Aperçu » / « Overview » dans les README (fr + en) avec une capture
  d'illustration de la fenêtre principale (`docs/pictures/interface.png`) :
  source morfPhoto, statistiques de la photothèque et dossiers surveillés. Les
  valeurs, chemins et hôtes sont des données d'exemple anonymisées.

## [0.10.12] - 2026-08-23

### Corrigé

- L'exemple de chemin du dialogue « Mappage de chemins » n'affiche plus un nom
  d'utilisateur réel (`C:\Users\frede\...`) mais un repère générique
  (`C:\Users\<vous>\...`), pour ne pas diffuser une valeur propre à un poste.

## [0.10.11] - 2026-08-23

### Ajouté

- Avant « Envoyer la config », PhotoHub interroge `GET /api/v1/sources/ready`.
  Si le helper privilégié de morfPhoto n'est pas démarrable, l'envoi s'arrête
  sans transmettre le mot de passe.

## [0.10.10] - 2026-08-23

### Ajouté

- Livrable Windows : `morfproject.json` (`windows-x86_64-zip`) et
  `scripts/windows/package-win.ps1`, pour que `package-all --sync` sous Windows
  publie le zip sur la release GitHub.
- Copie vendorée de morfUpdate alignée sur 0.4.5.

## [0.10.9] - 2026-08-22

### Modifié

- Pendant une passe, une seule ligne d'état (`Indexation… dossier 2/6 · 1 247
  fichiers examinés`) et la barre en pourcentage. Le bilan (connus, ajoutés,
  mis à jour, disparus, erreurs) n'apparaît que lorsque la barre disparaît.

## [0.10.8] - 2026-08-22

### Modifié

- Resynchroniser la copie vendorée de morfUpdate vers 0.4.3.

## [0.10.7] - 2026-08-22

### Modifié

- Barre d'indexation : le pourcentage est affiché sur la barre. Première passe explicitement nommée « comptage des fichiers » (sans EXIF), avec un % de dossiers comptés. Ensuite la barre réelle suit `files_seen / files_total`.

## [0.10.6] - 2026-08-22

### Corrigé

- Identifiants SMB validés en réel : **nom d'utilisateur Windows** dans les deux cas ; mot de passe de session (compte local) ou mot de passe **Microsoft** (compte lié). L'e-mail n'est pas l'identifiant SMB. L'assistant distingue les deux situations à côté du champ mot de passe (PIN / Hello / passkey exclus).
- Barre d'indexation : pourcentage sur les **fichiers** (`percent` de morfPhoto), barre indéterminée pendant la découverte ou si `percent` est `null`. Plus de 33 % / 66 % basés sur le nombre de dossiers. Interrogation plus fréquente pendant une passe. Résumé en fin de passe (examinés, déjà connus, ajoutés, erreurs).

## [0.10.5] - 2026-08-22

### Corrigé

- Déploiement MinGW après le lien : le Bash MSYS2 (déduit du compilateur, jamais du PATH Windows/WSL) reçoit `/usr/bin` et le dossier du `g++` dans `PATH`, pour que `grep`/`awk`/`ldd` existent aussi depuis PowerShell. `windeployqt` est cherché aussi sous `$QT_ROOT/bin`. Aucun `C:/msys64` en dur.

## [0.10.4] - 2026-08-22

### Corrigé

- Autoconfiguration SMB : le hostname du poste est l'identité canonique (`ASUS-DEV` → `/mnt/photos_asus-dev` + `smb-photos-asus-dev.cred`). Plus de fichier générique `smb-photos.cred` ni de point de montage `/mnt/photos` pour une nouvelle source.
- L'assistant affiche chaque étape (montage, fstab, JSON, redémarrage, `GET /status` et `GET /api/v1/roots`) et refuse un succès global si l'une d'elles échoue. Les erreurs d'authentification SMB sont distinguées des autres causes.
- Compte Windows local et compte Microsoft sont tous deux acceptés : l'identifiant est le nom de session ou l'e-mail, jamais un PIN ; aucun compte technique dédié n'est exigé.

## [0.10.3] - 2026-08-21

### Modifié

- Assistant d'accès réseau : identifiant ET mot de passe désormais éditables avant l'envoi de la config, et précision qu'ils sont ceux du compte Microsoft connecté (l'identifiant est l'email, pas le nom de profil local). Corrige l'échec d'authentification (STATUS_LOGON_FAILURE) sur les sessions à compte Microsoft.

## [0.10.2] - 2026-08-21

### Ajouté

- Enregistrement des compilations au niveau CMake (record_compile, vendoré) : la durée de compile est signalée à morfAnalytics quel que soit le déclencheur (cmake --build direct, morf upgrade, déploiement morfDeploy).

## [0.10.1] - 2026-08-21

### Corrigé

- Déploiement Windows : déduire le Bash MSYS2 du compilateur MinGW au lieu d'appeler `bash` du PATH, que PowerShell résout vers le Bash WSL (échec « No such file or directory » hors de VSCode). Aligné sur ComponentHub/SiteWatch.

## [0.10.0] - 2026-08-21

### Ajouté

- Bouton « Envoyer la config au serveur morfPhoto » (topologie serveur Linux) : un clic pousse la source SMB au lieu de coller des commandes ; le mappage local s'aligne sur le point de montage choisi par le serveur.

## [0.9.1] - 2026-08-21

### Modifié

- Resynchroniser la copie vendorée de morfUpdate vers 0.4.1.

## [0.9.0] - 2026-08-17

### Ajouté

- **Ajout de plusieurs dossiers en une fois.** « Ajouter un dossier… » permet désormais
  de sélectionner **plusieurs dossiers** (Ctrl/Maj) au lieu d'un seul - pensé d'abord
  pour un CD qui contient plusieurs dossiers (par année, par événement), mais utile aussi
  sur un poste de travail. Le dialogue de confirmation liste tous les dossiers avec leur
  **chemin serveur éditable** (pré-rempli par le mappage), signale ceux sans mappage, et
  le **support amovible + nom de volume** s'appliquent à toute la sélection (les dossiers
  d'un même CD partagent le volume). Chaque dossier est envoyé à morfPhoto qui reste
  l'autorité ; un échec sur l'un n'empêche pas les autres. (Sélecteur Qt non natif, requis
  pour la multi-sélection de dossiers.)

## [0.8.0] - 2026-08-17

### Modifié

- **Assistant d'accès réseau : trois topologies au lieu d'une.** Il ne suppose plus que
  morfPhoto tourne sur un Raspberry Pi. Un choix « morfPhoto tourne sur : » adapte les
  étapes :
  - **serveur Linux (Pi ou autre), photos partagées depuis ce PC** - partage SMB en un
    clic + commandes serveur généralisées (`cifs-utils` au besoin, montage `cifs`,
    `fstab`, rappel d'ajouter le point de montage à `roots`) ;
  - **ce PC Windows (morfPhoto et photos sur la même machine)** - aucun partage ni
    montage, juste le bloc `roots` à mettre dans `morfphoto.json` avec le dossier local ;
  - **autre PC Windows, photos partagées depuis ce PC** - partage ici + racine UNC
    (`//NOM-DU-PC/partage`) à déclarer dans le `roots` de la machine morfPhoto.
  La note « mot de passe » n'apparaît que pour le cas SMB depuis Linux ; un rappel
  « exiftool requis sur la machine morfPhoto » est ajouté. README FR + EN mis à jour.

## [0.7.0] - 2026-08-17

### Ajouté

- **Gestion des supports amovibles (CD/DVD, disques d'archive).** À l'ajout d'un
  dossier, une case « Support amovible » et un champ « Nom du support » (ex.
  `PHOTOS-2015`) déclarent une archive : morfPhoto ne marquera jamais ses photos
  disparues quand le disque est absent (elles restent dans les analyses, support
  éjecté et après un redémarrage). Un bouton **« Support amovible… »** permet de régler
  ce statut après coup. La table des dossiers gagne une colonne **« Support / Analyses »**
  (Fixe / Amovible « volume » / hors analyses). S'appuie sur morfPhoto 0.6.0.
- **Exclure un dossier des analyses sans perdre ses données.** Bouton
  **« Exclure des analyses » / « Réintégrer aux analyses »** : les photos restent
  indexées et consultables, seules les analyses de morfAnalytics les ignorent. Geste
  réversible, clairement distinct de la suppression.
- **Supprimer des données (définitif).** Bouton **« Supprimer des données… »** :
  suppression irréversible par dossier sélectionné, par année, par boîtier, ou totale
  (remise à zéro). Choix pré-remplis (années et boîtiers connus), double confirmation
  et saisie de `SUPPRIMER` exigée pour la remise à zéro complète. Les fichiers d'origine
  sur le disque ou le CD ne sont jamais touchés.

## [0.6.4] - 2026-08-15

### Ajouté

- **Cadence de l'indexation automatique affichée.** Sous le résumé de la dernière
  passe, PhotoHub indique maintenant si l'indexation de fond est active et à quelle
  fréquence (« auto : une fois par jour ») ou si elle est désactivée (« auto désactivée
  (à la demande) »), d'après le nouveau champ `watch` de morfPhoto 0.5.4. Le bouton
  d'indexation à la demande reste la voie manuelle pour prendre les ajouts tout de suite.

## [0.6.3] - 2026-08-15

### Ajouté

- **Annonce de présence sur morfBeacon**, comme ComponentHub et SiteWatch. PhotoHub
  reste un client (il découvre morfPhoto par capacité), mais se rend désormais visible
  dans la carte de l'écosystème : heartbeat UDP `morfbeacon/1` + endpoint `/status`
  (et `/healthz`) via `morfbeacon::PresenceService`, sur le port **8882** de l'`appRange`
  (réservé dans `morfTools/ecosystem.json`, hors du bloc des services). L'application
  apparaît quand elle est ouverte et passe « hors ligne » à sa fermeture. Capacité
  annoncée : `photo_client`. Bibliothèque **morfBeacon** vendorée dans
  `third_party/morf/beacon` (0.6.1, alignée sur la source).

## [0.6.2] - 2026-08-15

### Modifié

- **Barre de progression d'indexation déterminée.** Elle tournait en boucle
  (indéterminée, « Indexation en cours… ») faute de données. Elle reflète désormais la
  progression exposée par morfPhoto 0.5.3 : barre remplie selon les dossiers traités
  (`folders_done` / `folders_total`) et libellé « Indexation… dossier X/N · M fichiers ·
  <dossier courant> ». Repli propre sur l'ancienne barre indéterminée si morfPhoto ne
  fournit pas encore la progression (compatibilité descendante).

## [0.6.1] - 2026-08-14

### Corrigé

- **Analyses avancées : choix du morfAnalytics selon le morfPhoto sélectionné.** Le
  bouton ouvrait toujours le premier morfAnalytics entendu, quel que soit le morfPhoto
  choisi. Il vise désormais l'instance morfAnalytics du **même hôte** que le morfPhoto
  sélectionné (parc multi-machines : chaque machine a son couple morfPhoto/morfAnalytics,
  l'analyse reste locale à sa source). À défaut d'instance co-localisée, repli sur la
  première entendue, le paramètre `source` garantissant l'analyse de la bonne photothèque.

## [0.6.0] - 2026-08-14

### Modifié

- **Analyses avancées : le contexte de la source est conservé.** Le bouton
  « Analyses avancées… » ouvre désormais `/photo?source=<morfPhoto sélectionné>` :
  morfAnalytics ouvre directement les analyses de la MÊME photothèque que celle en
  cours dans PhotoHub, sans redemander la source. L'URL est construite au clic à
  partir de l'instance morfPhoto active.

## [0.5.0] - 2026-08-13

### Ajouté

- **Assistant d'accès réseau** (`Fichier > Assistant d'accès réseau…`) : rend le
  partage des photos accessible à un utilisateur non spécialiste. PhotoHub détecte
  automatiquement le nom du PC, l'adresse IP du LAN et le **compte Windows** (souvent
  différent du dossier de profil, source classique d'échec du montage SMB). Il crée
  le partage Windows **en lecture seule** en un clic (élévation UAC) et génère les
  commandes du Raspberry Pi (montage + `fstab`) déjà remplies, prêtes à coller, avec
  un rappel clair sur le mot de passe (session Windows / compte Microsoft, jamais un
  code PIN). Les commandes se copient dans le presse-papiers.

## [0.4.0] - 2026-08-13

### Ajouté

- **Fenêtre « Dossiers retirés »** (`Fichier > Dossiers retirés…`) : les dossiers
  retirés (retrait doux) quittent la liste principale pour ne plus l'encombrer et se
  consultent dans une fenêtre dédiée, avec un bouton **Restaurer** et l'horodatage du
  retrait. Le nombre de dossiers retirés apparaît dans l'entrée de menu, grisée tant
  qu'il n'y en a aucun.
- **`restoreFolder`** dans le client morfPhoto (`POST /api/v1/folders/{id}/restore`).

### Modifié

- La liste principale des dossiers surveillés n'affiche plus que les dossiers actifs :
  les dossiers retirés en sont filtrés (champ `deleted_at`).

## [0.3.0] - 2026-08-13

### Ajouté

- **Mappage de chemins Windows ↔ Linux** (`Fichier > Mappage de chemins…`) :
  morfPhoto tourne sur Linux ARM64 (Raspberry Pi) et accède aux photos via un
  montage réseau (ex. `/mnt/photos` → `C:\Users\frede\Pictures`). PhotoHub
  stocke désormais ces correspondances dans `QSettings` (registre Windows) et
  les applique automatiquement lors de l'ajout d'un dossier.
  Le dialogue de configuration présente un tableau éditable pré-rempli avec le
  dossier Images de l'utilisateur et la racine `/mnt/photos` par défaut.

### Modifié

- **"Ajouter un dossier"** : retour au sélecteur natif Windows (`QFileDialog`)
  démarrant dans `Pictures`. PhotoHub traduit le chemin local en chemin serveur
  via les mappages configurés, puis affiche un dialogue de confirmation avec
  les deux chemins. L'utilisateur peut corriger le chemin serveur à la main si
  nécessaire. morfPhoto reste l'autorité finale (périmètre, existence, droits).
  Un avertissement s'affiche si aucun mappage n'est configuré.

## [0.2.3] - 2026-08-13

### Corrigé

- **Dialogue "Ajouter un dossier" guidé (cross-platform)** : le `QInputDialog` texte
  libre de 0.2.2 ne suffisait pas à empêcher la saisie d'un chemin Windows alors que
  morfPhoto s'exécute sur un serveur Linux. Remplacé par un `QDialog` structuré :
  - un **combo** liste toutes les racines autorisées (chemins serveur) ;
  - un **champ texte** est initialisé sur la racine sélectionnée et se met à jour
    automatiquement si l'on change de racine dans le combo ;
  - un avertissement explicite signale que le chemin doit correspondre au
    système de fichiers du serveur, pas au poste local.
  L'utilisateur ne peut qu'étendre un chemin serveur existant, ce qui élimine
  la confusion avec les chemins Windows (`C:\...`).

## [0.2.2] - 2026-08-13

### Corrigé

- **Ajout de dossier inutilisable depuis Windows** : la correction 0.2.1 introduisait
  une validation locale des chemins qui était structurellement incorrecte en contexte
  cross-platform : PhotoHub tournant sur Windows ouvrait un sélecteur de fichiers
  *local* (`QFileDialog`) et comparait les chemins Windows (`C:/...`) aux racines
  autorisées de morfPhoto, qui sont des chemins *serveur* Linux (`/mnt/photos`…).
  La validation bloquait donc toujours. Corrigé en remplaçant `QFileDialog` par
  `QInputDialog` (saisie texte) pré-remplie avec la première racine autorisée : l'utilisateur
  saisit directement le chemin tel que le serveur morfPhoto le voit. morfPhoto reste
  l'autorité de validation (périmètre, existence, droits). `#include <QDir>` supprimé
  (devenu inutile).

## [0.2.1] - 2026-08-13

### Corrigé

- **Sélection d'un dossier hors périmètre** : lorsque l'utilisateur choisissait un
  dossier non couvert par les racines autorisées de morfPhoto, l'erreur renvoyée par
  l'API (403) remontait sous forme d'un message générique peu explicite
  ("n'a aucune racine autorisée"). PhotoHub valide désormais le chemin localement
  avant l'appel API : les deux chemins sont normalisés (`QDir::cleanPath`, casse
  ignorée) pour être robustes sur Windows et les montages réseau. Si le dossier choisi
  n'est sous aucune racine autorisée, un message clair liste le dossier sélectionné et
  les racines permises, sans solliciter morfPhoto.

## [0.2.0] - 2026-08-11

### Ajouté

- **Icône de l'application** (fenêtre + exécutable Windows) : appareil photo stylisé.
- **Barre de menus** : *Fichier > Quitter* ; *Aide > Rechercher les mises à jour…*
  et *À propos de PhotoHub*.
- **Vérification des mises à jour** via **morfUpdate** (GitHub Releases), vendoré dans
  `third_party/morf/update` (resync par `scripts/sync-morf`). Vérification
  automatique et silencieuse au démarrage (comme ComponentHub et SiteWatch) ;
  vérification manuelle depuis le menu Aide (affiche aussi « à jour » et les erreurs).
- **Racines autorisées affichées** : PhotoHub lit `GET /api/v1/roots` de morfPhoto,
  montre le périmètre permis, ouvre le sélecteur de dossier sur la première racine, et
  prévient clairement si aucune racine n'est configurée. morfPhoto reste l'autorité
  (refus 403 hors périmètre).

## [0.1.1] - 2026-08-11

### Corrigé

- **Le dossier de build Windows n'était pas autonome** : les DLL Qt et MinGW
  manquaient à côté de l'exécutable, qui ne se lançait qu'avec MinGW sur le PATH.
  Ajout des post-builds `windeployqt` (DLL Qt, plugin `platforms/qwindows.dll`,
  runtime du compilateur) et `scripts/windows/deploy-mingw.sh` (DLL non-Qt de
  `/mingw64/bin` : runtime gcc, ICU, pcre2, zlib...). L'exe se lance désormais en
  autonome (double-clic, machine sans MinGW). Même mécanisme que SiteWatch.

## [0.1.0] - 2026-08-11

Première version. Application desktop du domaine photo, client pur de morfPhoto.

### Ajouté

- **Découverte par capacité** (`BeaconDiscovery`) : écoute des heartbeats morfBeacon
  (UDP 45454), repère morfPhoto par sa capacité `photo_index` sans adresse codée en
  dur, purge les instances qui ne s'annoncent plus. Sélection de la source dans une
  liste, auto-sélection du premier détecté.
- **Client HTTP** (`MorfPhotoClient`) : dialogue asynchrone avec `/api/v1` (résumé,
  dossiers, déclenchement d'indexation, état). Ne lit jamais les fichiers, ne lance
  jamais ExifTool, ne connaît pas SQLite.
- **Interface** (`MainWindow`, Qt Widgets) : statistiques de la photothèque (photos,
  boîtiers, objectifs, dossiers actifs, disparues) ; gestion des dossiers surveillés
  (ajouter via un sélecteur, activer/désactiver, retirer en retrait doux avec
  confirmation) ; indexation incrémentale ou complète avec suivi d'état et barre de
  progression ; rafraîchissement périodique.
- **Enrichissement optionnel** : bouton vers les analyses avancées si un service
  annonce la capacité `photo_analytics` (morfAnalytics). Aucune dépendance forte.
- Multi-plateforme : Windows, Linux x86_64, Raspberry Pi (ARM64). Qt Widgets +
  Network uniquement, aucune autre dépendance.

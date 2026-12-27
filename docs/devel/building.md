---
layout: default
title: Building
parent: Developers
nav_order: 2
---

# Building

## With the Sailfish SDK

With the [Sailfish SDK](https://docs.sailfishos.org/Tools/Sailfish_SDK/Installation/) installed:

```bash
sfdk config target SailfishOS-5.0.0.62-aarch64
sfdk qmake harbour-askare.pro
sfdk make
mkdir -p build-daemon && cd build-daemon
sfdk qmake ../daemon/askare-daemon.pro
sfdk make
cd ..
sfdk rpm
```

The RPM spec performs both builds in separate directories and installs the GUI, `askare-daemon`, and its enabled user-service unit. Install that RPM on a connected device, then start the service once for the current session; the package's `user-session.target.wants` link starts it in later sessions:

```bash
systemctl --user start askare-daemon.service
systemctl --user status askare-daemon.service
journalctl --user -u askare-daemon.service
```

`sfdk deploy --sdk` remains useful for iterative GUI changes, but it does not replace installing the RPM when the daemon or service file changes. The app has been built for Sailfish OS 5.0.

## Continuous integration

RPMs are built by [`.github/workflows/build.yml`](https://github.com/fravaccaro/harbour-askare/blob/main/.github/workflows/build.yml) for `aarch64`, `armv7hl` and `i486` on every push to `main` and on pull requests, and attached to a GitHub release when one is published. The same workflow builds and runs the daemon-protocol and session tests with desktop Qt.

The documentation site is built by `.github/workflows/pages.yml` (Jekyll with the just-the-docs theme, configured in `_config.yml`) and deployed to GitHub Pages. The marketing page under `landing/` is kept out of that build; its published copy lives in the portfolio site.

## Packaging notes

The SDK packaging path does not always strip binaries by itself, so `rpm/harbour-askare.spec` strips both executables before the package is sealed. The spec also carries the Chum metadata block and excludes automatic `Provides:` for the bundled Opal QML modules. Installing `/usr/bin/askare-daemon` and `/usr/lib/systemd/user/askare-daemon.service` deliberately makes this fork incompatible with Harbour; the existing GUI package and executable remain `harbour-askare`.

The runtime dependencies are the Silica components, the WebView, the notification and D-Bus QML plugins, and `systemd-user-session-targets` for user-session enablement. Sailfish Secrets is linked through `pkgconfig(sailfishsecrets)` in both targets, and the daemon links the C++ Nemo notification library through `pkgconfig(nemonotifications-qt5)`. The old GUI keep-alive and multimedia dependencies are gone because the daemon now owns reminder publication.

`main.cpp` claims the application's bus name, so the build needs `QT += dbus` and the spec a `BuildRequires: pkgconfig(Qt5DBus)`. The daemon also uses D-Bus for the profile query and notification actions. Its unit is installed with a relative link in `user-session.target.wants`, so package removal removes the enablement with it.

## Tests

The recurrence engine, the ICS layer, what a save composes, the default-list rules, the account a copy belongs to, the session that binds it and the HTTP client carry QtTest cases under `tests/`, each directory with a `.pro` of its own. None is part of the app's build. The first three need only Qt 5 Core and Test, so they run on a desktop as they stand; `tests/taskedit` and `tests/store` need Qt 5 Sql as well, since they follow the copy of the tasks into a real database - opened in a temporary data directory of its own rather than the device's - and `tests/http` and `tests/session` need Qt 5 Network, a server of their own being a socket on the loopback that answers when the test tells it to. The session test signs in twice through that server, so it is the one that takes a moment; it needs no Sailfish SDK either, `tests/stubs` standing in for Sailfish Secrets. Build them in a directory of their own, since a `.pro` writes its Makefile and objects where it is run:

```bash
mkdir -p /tmp/askare-tests/ics && cd /tmp/askare-tests/ics
qmake /path/to/harbour-askare/tests/ics/ics.pro
make
./tst_ics
```

`tests/recurrence`, `tests/defaultlist`, `tests/taskedit`, `tests/store`, `tests/session`, `tests/http` and `tests/daemonprotocol` are built the same way, around `recurrence.pro`, `defaultlist.pro`, `taskedit.pro`, `store.pro`, `session.pro`, `http.pro` and `daemonprotocol.pro`. The protocol test uses only a temporary owner-local socket and covers partial and malformed JSON-line input. The session test also covers GUI-to-daemon delegation and cancellation of a stale Secrets reply during logout.

## Translations

English and Italian ship with the app. Translators work on the [Transifex project](https://explore.transifex.com/fravaccaro/askare). A new language is a further `.ts` file beside it:

1. Copy `translations/harbour-askare.ts` to `translations/harbour-askare-<code>.ts`.
2. Add it to `TRANSLATIONS` in `harbour-askare.pro`.
3. Translate it with Qt Linguist and build; `sailfishapp_i18n` compiles and installs the `.qm`.
4. Add the language to the desktop file's strings too, which are a resource of their own: write the code into `translations/desktop/LINGUAS`, create the `.po` beside it with `msginit`, and run `scripts/desktop-translations.sh`.

The daemon's reminder strings reuse the `harbour-askare` translation context. `harbour-askare.pro` includes `daemon/remindernotifier.cpp` in an `lupdate_only` scope, so translation updates see those strings without linking the notifier into the GUI.

Compiled `.qm` files are build artefacts and stay out of the repository.

### The strings in the desktop file

`harbour-askare.desktop` carries two strings of its own: the app's `Comment`, and the `Description` of the share method, which is what the system's sharing list calls Askare. Neither can come from the `.ts` files. A desktop file is read by the launcher and the sharing dialog rather than by the app, and each language needs a line of its own in the file - `Comment[it]`, `Description[it]` - in the style the desktop entry specification defines. A language code covers its regions, so `Description[it]` is what an `it_IT` phone reads, and a region needs a line only where the wording differs.

There is no way round that in a Harbour package. `MDesktopEntry` can take a translation from a catalog instead, through an `X-Amber-Translation-Id-Description` key, but it loads the catalog from `/usr/share/translations`, and a Harbour package may install nothing outside `/usr/share/harbour-askare`. The Sailfish Share documentation says as much: a method description is localised with desktop entry keys and falls back to the unlocalised value.

So they travel as **gettext**, a second Transifex resource beside the Qt one:

| File | Is |
|---|---|
| `harbour-askare.desktop.in` | the template, which holds the English and the notes to the translators |
| `translations/desktop/harbour-askare.pot` | the source resource, uploaded to Transifex |
| `translations/desktop/<code>.po` | what a translator sends back |
| `translations/desktop/LINGUAS` | the languages the next run should write |
| `harbour-askare.desktop` | **generated**, and committed |

`scripts/desktop-translations.sh` does the whole round trip: `xgettext` rewrites the `.pot` from the template, `msgmerge` brings each `.po` up to date with it, and `msgfmt --desktop` writes the desktop file with a translated line above every source one. Run it after editing the template or pulling translations, and commit what it changes.

The desktop file is generated **and committed** on purpose: the package is built by the SDK, by GitHub Actions and by OBS, and none of them should need gettext to produce a file that changes twice a year. The file says at the top that it is generated, since an edit made in it rather than in the template would be dropped by the next run.

The app's own **New task**, in the pulley menu, is a different string in a different resource and is translated separately.

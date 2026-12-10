# 0039: The Windows download

Status: accepted (2026-12-08)

The official release ships Windows as a plain zip with the game's .exe, no installer
(Endymion, 2026-12-08). Windows had built in CI until October and never been run; the
release calls for Windows testers.

**Decision:**

1. **A zip of one folder, `SkiesEternal/`, no installer.** `platforms/windows/package.py`
   packs it from a `windows-x64-release` build: `skies-eternal.exe`, the DLLs it loads,
   dcaudio, the licences and the player's README. Unzipped anywhere, it runs; the port's
   own folder stays SDL's pref path, `%APPDATA%\Skies Eternal`, as on every desktop.
2. **Built in CI** on `windows-latest` with clang-cl (the Build workflow's `windows`
   input), the only Windows machine the project has. A clang cross-compile against
   mingw-w64's headers catches source errors in a cloud session first, but it cannot
   link against the MSVC-built Dawn, so it never makes the download.
3. **Self-contained.** The Visual C++ runtime goes in app-local from Visual Studio's
   redistributable folder (Dawn, nod and the game all need it), so players install
   nothing. `package.py` follows every import of the .exe and each DLL it takes, and
   refuses a DLL that is neither in the folder nor part of Windows 10.
4. **A GUI program with its log in a file.** A double-click opens no console window;
   the log goes to `skies-eternal.log` in the port's own folder, the last session's kept
   as `.previous.log`, for testers' reports. Output redirected from a console still goes
   where it was sent.
5. **The ship icon, version information and a manifest in the .exe.** The icon is the
   Linux desktop icon's rounded square at the .ico sizes. The version information names
   Endymion (itsendymion), the release's pseudonym. The manifest makes the C library take
   UTF-8 paths (a user folder with letters outside the system's code page), allows long
   paths and declares the DPI awareness SDL sets.
6. **Unsigned.** An Authenticode certificate carries its holder's legal name. SmartScreen
   warns on the first start; the README walks through More info > Run anyway.
7. **Nothing of the builder's in what ships.** `package.py` fails on the build machine's
   home folder, user name or git identity in any file, and on anything listed in
   `SKIES_PRIVATE_PATTERNS`; CI's own paths (`D:\a\...`) name nobody.

docs/windows.md has the details.

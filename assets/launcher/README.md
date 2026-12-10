# Launcher assets

The launcher (docs/launcher.md) draws its sky, clouds, islands and ship itself; these are
its typefaces, compiled into the port by `cmake/EmbedFile.cmake`.

| File | Typeface | Used for |
| --- | --- | --- |
| `Fredoka-Medium.ttf`, `Fredoka-SemiBold.ttf` | Fredoka 2.001 (static instances from Google Fonts) | option names and help |
| `IMFellEnglishSC-Regular.ttf` | IM FELL English SC 3.00 | deck names and Set Sail |

Both are under the SIL Open Font License 1.1 ([OFL.txt](OFL.txt)), which allows bundling
them with software. The logo is `assets/title/eternal-logo.png`.

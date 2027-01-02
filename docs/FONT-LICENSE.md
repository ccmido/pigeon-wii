# Fonts

`data/font.png` and `data/words.png` are pictures of text, drawn by
`tools/make-words.ps1` with fonts installed on Windows: **Segoe UI Bold** (the
words of the game) and **Consolas Bold** (the calibration screen). Both fonts
belong to Microsoft. No font file is in this repository or in the game.

To use other fonts, for example free ones before a public release:

    powershell -ExecutionPolicy Bypass -File tools/make-words.ps1 -Font "Name" -Latin "Name"

`samples/hello3d` still uses the GRRLIB font; see `samples/hello3d/FONT-LICENSE.md`.

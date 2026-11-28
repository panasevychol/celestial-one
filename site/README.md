# Website

Static page published to GitHub Pages by `.github/workflows/pages.yml` (on pushes to `main` that
touch `site/`). No build step: plain HTML and CSS.

Preview locally:

```bash
python3 -m http.server -d site 8000   # then open http://localhost:8000
```

Screenshots: `img/celestial-one.jpg`, `img/celestial-bass.jpg`, the plugin window, taken
in a DAW (2026-11-28), scaled to 1100 px wide, JPEG quality 82 (`sips -s format jpeg -s formatOptions 82
--resampleWidth 1100 in.png --out site/img/<name>.jpg`). Retake them after UI changes. If one is
missing, its card shows a tolex-coloured panel with the plugin's name.

Demos (`audio/`, AAC 160 kbps, mono), two per plugin, played by the small player in each card:

| File | Source (the author's recordings, 2026-11-28) | Settings |
|---|---|---|
| `one-clean.m4a` | guitar, clean part | Clean Sparkle preset |
| `one-metal.m4a` | guitar, metal part | High Gain preset, BOOST off |
| `bass-clean.m4a` | bass, clean part | Clean Round preset |
| `bass-metal.m4a` | bass, metal part | Full Roar preset, BOOST on |

Recorded, rendered through the plugins in a DAW and trimmed to the same 14.5 s by the author; here
only RMS-matched to about -18 dBFS (peaks at most -1 dBFS, which keeps the clean guitar a little
quieter), made mono (both channels were identical) and encoded with
`afconvert -f m4af -d aac -b 160000 in.wav site/audio/<name>.m4a`. Re-render them after voicing changes.

Download links point at `releases/latest/download/<name>`, so the asset names in
`scripts/package.sh` (`CelestialOne-macOS.pkg`, `CelestialOne-Windows-Setup.exe`) must not change.
`fonts/UncialAntiqua-Regular.ttf` is the plugin's logo font (SIL OFL, `fonts/UncialAntiqua-OFL.txt`).

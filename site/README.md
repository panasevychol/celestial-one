# Website

Static page published to GitHub Pages by `.github/workflows/pages.yml` (on pushes to `main` that
touch `site/`). No build step: plain HTML and CSS.

Preview locally:

```bash
python3 -m http.server -d site 8000   # then open http://localhost:8000
```

Screenshots: `img/celestial-one.jpg`, `img/celestial-bass.jpg`, the plugin window taken by the user
in a DAW (2026-11-28), scaled to 1100 px wide, JPEG quality 82 (`sips -s format jpeg -s formatOptions 82
--resampleWidth 1100 in.png --out site/img/<name>.jpg`). Retake them after UI changes. If one is
missing, its card shows a tolex-coloured panel with the plugin's name.

Demos (`audio/`, AAC 160 kbps, mono), two per plugin, played by the small player in each card:

| File | Source DI (the user's recordings) | Settings |
|---|---|---|
| `one-clean.m4a` | single-coil guitar (2026-11-21) | Clean Sparkle preset |
| `one-metal.m4a` | humbucker, lowered input (2026-11-24) | Scooped Metal preset, BOOST off |
| `bass-clean.m4a` | bass (2026-11-21) | Clean Round preset |
| `bass-metal.m4a` | bass (2026-11-21) | Full Roar preset, BOOST on |

Made with `celestial-render` (preset values passed as knob flags), cut to 20 s with a 1 s fade-out,
RMS-matched to about -18 dBFS (peaks at most -1 dBFS), then
`afconvert -f m4af -d aac -b 160000 in.wav site/audio/<name>.m4a`. Re-render them after voicing changes.

Download links point at `releases/latest/download/<name>`, so the asset names in
`scripts/package.sh` (`CelestialOne-macOS.pkg`, `CelestialOne-Windows-Setup.exe`) must not change.
`fonts/UncialAntiqua-Regular.ttf` is the plugin's logo font (SIL OFL, `fonts/UncialAntiqua-OFL.txt`).

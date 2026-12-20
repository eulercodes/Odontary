# Brand guidelines

Name: **Odontary** (always this spelling). Tagline: **Better dental data. Better AI.**

## Logo
The mark is the supplied orbital-ring tooth (`logo-source.png`, 1254 × 1254 RGBA, transparent background).

| File | Use |
|---|---|
| `logo-on-dark.png` | Mark for dark backgrounds (white tooth) |
| `logo-on-light.png` | Mark for light backgrounds (tooth recolored navy) |
| `logo.svg`, `logo-dark.svg`, `logo-light.svg`, `icon.svg` | SVG wrappers with the PNG artwork embedded; **not true vector paths** |
| `../icons/app-icon.*` | Rounded-square navy app icon: PNG 16–512 and 1024, ICO, ICNS |
| `../banners/*.svg`, `../social/social-preview.*` | README/GitHub banners; social preview PNG is exactly 1280 × 640. They embed the sample radiograph from `../samples/` (provenance unverified) |

## Usage
- Keep clear space around the mark of at least 10% of its width.
- Use the dark-background variant on navy; use the light variant on white or light gray.
- Do not recolor, stretch, rotate or add effects to the mark.
- Minimum size: 16 px for the app icon; the full mark is best at 32 px and above.

## Regeneration
`python3 tools/generate_branding.py` rebuilds all derived assets from `logo-source.png` (needs Pillow and NumPy).

## Known limitation
The original artwork is raster. A hand-traced vector master has not been produced; the SVGs embed 512 px PNGs. Replace them with a true vector trace when one is available.

# Theme Decorator v1.1.0 — enhanced source project

This is a source project for a Geometry Dash Geode mod. It is not a compiled `.geode` installer.

## Enhancements
- Eight separate visual presets: Electro, Void, Valentine, Underwater, Modern, Sky High, Earthly and Hell.
- Procedural scenery layers with blocks, decorative spikes, slopes and square detail clusters.
- Theme-specific palettes, skyline rhythms, motifs and movement accents.
- AI JSON copy/paste decoration workflow retained.
- Generated scenery is intended to be non-interactive decoration.

## Build
Build with the Geode SDK version declared in `mod.json` and test in Geometry Dash 2.2091.
The project targets Windows, Android, macOS and iOS as declared in metadata. A successful compile does not guarantee runtime correctness; validate each target in-game.

## Important testing notes
This is an enhanced source draft, not a verified release. Object IDs, editor object-string fields, color-channel placement, movement trigger behavior, and NoTouch behavior must be validated in the target Geode/GD build. Back up a level before testing generated scenery.

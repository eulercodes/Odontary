# Release process

1. Versioning follows Semantic Versioning; the version is defined once in the root `CMakeLists.txt` (`project(Odontary VERSION ...)`).
2. Update `CHANGELOG.md`, `CITATION.cff` (`version`, `date-released`) and verify the documentation matches behaviour.
3. Ensure CI passes on all three platforms.
4. Choose and add a license before the first public release (see `LICENSE`).
5. Tag `vX.Y.Z` and push. `release.yml` builds each platform and creates a **draft** GitHub release with zipped artifacts for the maintainer to review and publish.

Current packaging: Windows `windeployqt` folder, macOS DMG via `macdeployqt`, Linux raw executable. These workflows have not been executed yet. AppImage packaging, code signing and notarization are not implemented.

# Changelog

All notable changes are documented here. The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/) and the project uses [Semantic Versioning](https://semver.org/).

## [v0.2.0] - 2026-12-22

### Added
- Annotation workstation: draw, select, move and resize bounding boxes on the viewer; annotation list and editing panel; present / absent / uncertain findings (absent and uncertain can be recorded without a region); FDI dental chart with per-image tooth status, finding badges and click-to-filter; undo and redo; delete with history.
- Image adjustments for display only: brightness, contrast, gamma, invert and 90° rotation.
- Edit menu, tool shortcuts (V, B), undo/redo/delete shortcuts.
- 36 additional tests, also run under AddressSanitizer.

- Clinical review workflow (ADR 0007): project-local users and roles, image assignment, submit for review, independent review (accept, reject with reason, reviewer edits), disagreement list, adjudication, return to annotator, image approval and locking, reopening; Review panel, Workflow and Review columns, Review menu (sign in, users, disagreements).
- Schema migration 3: image workflow, reviews, default `local-user` administrator; database triggers that lock approved images and make reviews, annotation revisions and the audit log append-only.
- 50 additional tests (173 total), also clean under AddressSanitizer.

### Changed
- Screenshots now show the annotation workstation with demonstration annotations.

### Fixed
- Crash risk when the main window was destroyed while a box was selected (scene selection signal fired into destroyed panels).

## [0.1.0] - 2026-12-20

### Fixed
- macOS CI workflow: moved to the `macos-15` runner (`macos-14` was retired) and install Ninja before configuring.

### Added
- Repository foundation: documentation, ADRs, CMake build, CMake presets, GitHub Actions workflows, issue and pull request templates.
- Branding assets derived from the supplied Odontary logo: logo variants, application icons (PNG, ICO, ICNS), banners, social preview.
- Qt 6 Widgets main window with dockable image repository and properties panels, toolbar, menus, dark and light themes, splash screen and About dialog.
- Local projects stored as `<name>.odontary/` folders with a SQLite database, versioned migrations, audit log, database backup and restore.
- Image import for PNG, JPEG, TIFF and uncompressed monochrome DICOM (files, folders, drag and drop) with SHA-256 duplicate detection, integrity verification, quality heuristics and DICOM identifying-tag detection.
- Image viewer with zoom, pan, fit-to-window and original-size modes.
- Annotation foundation without UI: FDI tooth model, normalized bounding-box geometry, annotation validation (present/absent/uncertain), schema migration 2 (annotations, revisions, tooth status), annotation repository with optimistic revision checks and soft delete, in-memory undo/redo service.
- GoogleTest suite (87 tests) using synthetic data only.
- Sample panoramic radiograph (`assets/samples/`) used in banners, social preview and screenshots; provenance and license unverified.
- Apache License 2.0 (`LICENSE`) and `NOTICE`.

[Unreleased]: https://github.com/eulercodes/Odontary/compare/v0.1.0...HEAD
[0.1.0]: https://github.com/eulercodes/Odontary/releases/tag/v0.1.0

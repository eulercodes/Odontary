<p align="center">
  <img src="assets/banners/readme-banner.svg" alt="Odontary — Better dental data. Better AI." width="100%">
</p>

# Odontary

**Better dental data. Better AI.**

Odontary is an open-source, cross-platform desktop workstation for organizing panoramic dental radiographs (OPG), annotating dental findings, reviewing clinical labels and producing structured datasets for computer vision research. It is a native C++20 / Qt 6 Widgets application. It works offline and keeps all data in a local project folder.

> **Research and dataset engineering tool.** Odontary is not an autonomous diagnostic system, is not a certified or approved medical device, and makes no diagnostic or treatment claims. Do not use it to make clinical decisions.

## Current status

Odontary **v0.1.0** was released on 2026-12-20. This tree is at version **0.1.0 plus the Phase 2 annotation workstation (unreleased)**. Only the items below exist today; everything else is on the [roadmap](ROADMAP.md).

| Implemented | Not yet implemented |
|---|---|
| Native Qt 6 main window with dockable panels, menus, toolbar, dark and light themes | Viewer rotation applies only to the view; per-image display settings are not saved |
| Local projects (create, open, close) with a SQLite database and managed image storage | Review workflow, users, adjudication (Phase 3) |
| Versioned database migrations and database backup/restore | Datasets, patient-level splitting, YOLO/JSON/CSV export (Phase 4) |
| Image import: PNG, JPEG, TIFF and uncompressed monochrome DICOM; single files, folders, drag and drop | ONNX Runtime inference (Phase 5) |
| SHA-256 duplicate detection, decode-based integrity checking, copy verification | Image adjustments (brightness, contrast, gamma, inversion, rotation) |
| Heuristic image quality status, dimension and metadata inspection | DICOM de-identification (identifying tags are only detected and flagged) |
| DICOM identifying-tag detection and a burned-in-text review flag | Compressed DICOM transfer syntaxes, multi-frame and colour DICOM |
| Image viewer with zoom, pan, fit to window and original size | Project configuration import/export |
| Audit log entries for project creation, image import and annotation changes |
| Annotation workstation: draw, select, move and resize bounding boxes; caries / impacted tooth / periapical lesion; present, absent (no region) and uncertain findings; FDI dental chart with tooth status and click-to-filter; revision history; session undo/redo; annotations persist in the project |
| Display adjustments: brightness, contrast, gamma, invert, rotate in 90° steps (never modify originals or stored coordinates) | Dashboard |

## Screenshots

Real interface captures with a demo project and one sample panoramic radiograph (license and provenance not yet verified; see [assets/samples/README.md](assets/samples/README.md)). The annotations shown are demonstration boxes, not clinical findings.

![Odontary main window, dark theme](assets/screenshots/main-window-dark.png)

![Odontary main window, light theme](assets/screenshots/main-window-light.png)

## Supported platforms

| Platform | Status |
|---|---|
| Linux x86_64 (Ubuntu 24.04, GCC 13, Qt 6.4.2) | Built and all tests passing locally |
| Windows 10/11 x86_64 (MSVC) | CI workflow written, **not yet verified** |
| macOS Apple Silicon / Intel (Clang) | CI workflow written, **not yet verified** |

A platform is only listed as supported after its build has been verified. See [docs/BUILDING.md](docs/BUILDING.md).

## Technology stack

C++20, Qt 6 Widgets and Qt SQL (SQLite), CMake, DCMTK (optional, DICOM), GoogleTest, GitHub Actions. OpenCV, ONNX Runtime and a logging library are intentionally not linked yet; see [ADR 0006](docs/adr/0006-defer-opencv-onnx-logging.md).

## Build and run

```bash
# Ubuntu / Debian
sudo apt install cmake ninja-build g++ qt6-base-dev libqt6sql6-sqlite qt6-image-formats-plugins \
                 libgl1-mesa-dev libdcmtk-dev libgtest-dev
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
QT_QPA_PLATFORM=offscreen ctest --test-dir build --output-on-failure
./build/app/odontary
```

Windows and macOS instructions are in [docs/BUILDING.md](docs/BUILDING.md).

## Quick start

1. **File → New Project…**, enter a name, choose a parent folder. Odontary creates `<name>.odontary/`.
2. **File → Import Images…** or **Import Folder…**, or drag files and folders onto the window.
3. Select an image in the *Image Repository* dock to view it. Use the mouse wheel to zoom and drag to pan.
4. Press **B** (Draw Box), choose a category under *Annotations → New findings*, optionally click a tooth in the *Dental Chart*, and drag on the image. Press **V** to select, move or resize boxes. Undo with Ctrl+Z.
5. Review the *Image Properties* dock, including the quality status and the burned-in text review flag.

More detail: [docs/USER_GUIDE.md](docs/USER_GUIDE.md).

## Architecture overview

Four layers with dependencies pointing inward: `presentation` (Qt widgets) → `application` (project service) → `domain` (plain data types) ← `infrastructure` (SQLite, hashing, DICOM, image import). See [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md).

## Documentation

[Documentation index](docs/README.md) · [Project scope](docs/PROJECT_SCOPE.md) · [Annotation protocol](docs/ANNOTATION_PROTOCOL.md) · [Database schema](docs/DATABASE_SCHEMA.md) · [Privacy and security](docs/PRIVACY_AND_SECURITY.md) · [Testing](docs/TESTING.md)

## Roadmap

Phase 3 clinical review, Phase 4 dataset engineering, Phase 5 ONNX Runtime integration. Details in [ROADMAP.md](ROADMAP.md).

## Contributing

See [CONTRIBUTING.md](CONTRIBUTING.md), [CODE_OF_CONDUCT.md](CODE_OF_CONDUCT.md), [SECURITY.md](SECURITY.md) and [SUPPORT.md](SUPPORT.md). Never commit real patient data.

## License

Odontary is licensed under the [Apache License 2.0](LICENSE). See [NOTICE](NOTICE) for copyright and third-party components. The sample radiograph in `assets/samples/` is not covered by this license.

## Citation

See [CITATION.cff](CITATION.cff).

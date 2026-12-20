# Testing

GoogleTest, one executable (`odontary_tests`), synthetic data only (the sample radiograph in `assets/samples/` is not used by tests). Tests run headless with `QT_QPA_PLATFORM=offscreen`.

```bash
cmake --build build
QT_QPA_PLATFORM=offscreen ctest --test-dir build --output-on-failure
```

| Area | Location | Covers |
|---|---|---|
| Unit | `tests/unit` | SHA-256 vectors, migrations and constraints, quality heuristics, FDI numbering, bounding-box validity and coordinate conversion, annotation validation rules |
| Integration | `tests/integration` | Project creation/opening, import of PNG/JPEG/TIFF/DICOM, duplicate detection, corrupt files, folder import, cancellation, relative paths, audit entries, backup and restore, annotation repository (revisions, conflicts, soft delete, tooth filtering, tooth status, database constraints, migration from schema v1), undo/redo service |
| GUI | `tests/gui` | Main window project and import flow, table contents, viewer zoom and loading |

The `odontary_version` CTest runs the real executable with `--version`.

Last local run (Ubuntu 24.04, GCC 13.3, Qt 6.4.2, DCMTK 3.6.7): 87 tests passed. Windows and macOS have not been run. Annotation, review, dataset splitting and export tests will be added with those features.

Static analysis is not configured yet; `clang-format` is checked in CI.

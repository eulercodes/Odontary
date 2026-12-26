# Testing

GoogleTest with Qt Test for simulated input, one executable (`odontary_tests`), synthetic data only (the sample radiograph in `assets/samples/` is not used by tests). Tests run headless with `QT_QPA_PLATFORM=offscreen`.

```bash
cmake --build build
QT_QPA_PLATFORM=offscreen ctest --test-dir build --output-on-failure
```

| Area | Location | Covers |
|---|---|---|
| Unit | `tests/unit` | SHA-256 vectors, migrations and constraints, quality heuristics, FDI numbering, bounding-box validity and coordinate conversion, annotation validation rules, image adjustments (identity, invert, brightness, contrast, gamma, colour), roles and capabilities, username validation, review-status derivation (stale decisions, adjudication, inclusion rules) |
| Integration | `tests/integration` | Project creation/opening, import of PNG/JPEG/TIFF/DICOM, duplicate detection, corrupt files, folder import, cancellation, relative paths, audit entries, backup and restore, annotation repository (revisions, conflicts, soft delete, tooth filtering, tooth status, database constraints, migration from schema v1), undo/redo service, review service (user and role management, assignment and independence rules, submission rules, accept/reject/edit/adjudicate/return/approve/reopen, stale decisions, approval locking in code and by database triggers, append-only tables, audit entries, persistence), annotation edit guard |
| GUI | `tests/gui` | Main window project and import flow, viewer zoom and loading; box drawing, clamping, rotation-independent coordinates, select, move and resize with simulated mouse input (Qt Test); dental chart layout and clicks; full annotation flow through the main window (persist, filter by tooth, undo/redo, delete, edit, mark absent, tooth status, reopen project, close project); review workflow through the main window with several signed-in users (permissions per role, submission lock, accept/reject/adjudicate/return/approve/reopen, reviewer edits, workflow and review columns, disagreements dialog, persistence) |

The `odontary_version` CTest runs the real executable with `--version`.

Last local run (Ubuntu 24.04, GCC 13.3, Qt 6.4.2, DCMTK 3.6.7): 173 tests passed, and the same suite passes under AddressSanitizer. Windows and macOS have not been run. Annotation, review, dataset splitting and export tests will be added with those features.

Static analysis is not configured yet; `clang-format` is checked in CI.

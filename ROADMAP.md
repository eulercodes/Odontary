# Roadmap

Phases are ordered by dependency. Nothing below Phase 1 exists yet.

## Phase 0 — Repository foundation (done)
Documentation, branding, CMake, CI configuration, test infrastructure, native window.

## Phase 1 — Core desktop application (core done)
Done: main window, dockable UI, themes, projects, SQLite with migrations, image import, viewer, backup and restore.
Remaining: project configuration import/export, import running off the UI thread, DICOM compressed transfer syntaxes, DICOM de-identification workflow, verified Windows and macOS builds.

## Phase 2 — Annotation workstation (data layer done)
Done: FDI tooth model, normalized bounding-box geometry, annotation domain rules, schema migration 2, annotation repository with revision history and tooth status, undo/redo service.
Remaining: viewer overlay and box drawing tool, dental chart widget, annotation list and properties panels wired to the service, viewer adjustments, keyboard shortcuts.

Viewer adjustments (brightness, contrast, gamma, inversion, rotation), FDI dental chart, bounding boxes in normalized image coordinates, pathology categories (caries, impacted teeth, periapical lesions), present/absent/uncertain states, undo and redo, persistent annotations.

## Phase 3 — Clinical validation
Multi-user identity records, annotator assignment, independent review, disagreement tracking, adjudication, revision history, dataset approval.

## Phase 4 — Dataset engineering
Named datasets, filtering, versioning, patient-level splitting with recorded seeds, class statistics, YOLO / JSON / CSV export with validation, dashboard.

## Phase 5 — Advanced integration
ONNX Runtime inference module, prediction review kept separate from reference labels, uncertainty, active learning, polygons and masks, COCO and Pascal VOC export.

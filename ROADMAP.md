# Roadmap

Phases are ordered by dependency. Nothing below Phase 1 exists yet.

## Phase 0 — Repository foundation (done)
Documentation, branding, CMake, CI configuration, test infrastructure, native window.

## Phase 1 — Core desktop application (core done)
Done: main window, dockable UI, themes, projects, SQLite with migrations, image import, viewer, backup and restore.
Remaining: project configuration import/export, import running off the UI thread, DICOM compressed transfer syntaxes, DICOM de-identification workflow, verified Windows and macOS builds.

## Phase 2 — Annotation workstation (done)
FDI tooth model, normalized bounding boxes, annotation rules, schema migration 2, annotation repository with revision history and tooth status, undo/redo, viewer overlay with draw/select/move/resize, annotation panel, dental chart with status and filtering, display adjustments (brightness, contrast, gamma, invert, rotation), keyboard shortcuts.
Known gaps: no multiple open images, no zoom-to-box or box navigation shortcuts, display adjustments are not persisted, no polygon or mask tools.

Viewer adjustments (brightness, contrast, gamma, inversion, rotation), FDI dental chart, bounding boxes in normalized image coordinates, pathology categories (caries, impacted teeth, periapical lesions), present/absent/uncertain states, undo and redo, persistent annotations.

## Phase 3 — Clinical validation (done, with gaps)
Done: project-local user identities with roles, annotator and reviewer assignment, submission, independent review with enforced independence, accept / reject-with-reason / reviewer edit, disagreement tracking and list, adjudication, return to annotator, image approval with locking (code and database triggers), reopening, append-only review history and audit trail.
Gaps: no passwords or access control; no comparison of two independent annotators' complete label sets; no user deactivation or deletion; no multi-process locking; review-phase edits are not undoable.

## Phase 4 — Dataset engineering
Named datasets, filtering, versioning, patient-level splitting with recorded seeds, class statistics, YOLO / JSON / CSV export with validation, dashboard.

## Phase 5 — Advanced integration
ONNX Runtime inference module, prediction review kept separate from reference labels, uncertainty, active learning, polygons and masks, COCO and Pascal VOC export.

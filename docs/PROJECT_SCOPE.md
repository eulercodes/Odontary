# Project scope

## Objective
Provide a reliable, offline, native desktop tool that helps dental researchers and ML engineers organize panoramic radiographs (OPG), annotate findings, review labels and export training-ready datasets.

## Initial target
OPG images and three pathology classes: dental caries, impacted teeth, periapical lesions. The data model is intended to extend to other modalities and classes.

## Implemented
Projects, SQLite storage with migrations, image import (PNG, JPEG, TIFF, uncompressed monochrome DICOM), duplicate detection, quality heuristics, viewer with display adjustments, bounding-box annotation with an FDI dental chart, revision history and undo/redo, the review workflow (users and roles, assignment, independent review, adjudication, approval and locking), database backup and restore, dark and light themes. See the README for the current list.

## Not implemented
Datasets, patient-level splitting and export, dashboard, AI inference, de-identification tooling, authentication. See [ROADMAP](../ROADMAP.md).

## Exclusions
- Odontary is not a diagnostic system and never produces clinical conclusions.
- It does not train models; training stays in a separate Python/PyTorch workflow.
- It is not a PACS, has no networking, and does not upload data.
- No regulatory approval, clinical validation or medical-device certification is claimed.

## Future scope
Polygons and masks, COCO and Pascal VOC export, ONNX Runtime-assisted annotation with strict separation of predictions from clinical reference labels, centralized storage behind the existing persistence boundary.

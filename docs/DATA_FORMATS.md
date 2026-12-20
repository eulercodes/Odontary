# Data formats

## Input images
| Format | Notes |
|---|---|
| PNG, JPEG | Decoded by Qt |
| TIFF | Requires Qt TIFF plugin (`qt6-image-formats-plugins` on Debian/Ubuntu) |
| DICOM | Requires DCMTK at build time. Uncompressed, single-frame, monochrome only. Compressed transfer syntaxes, colour and multi-frame images fail import with an explanatory message. |

DICOM detection uses the `DICM` preamble marker or the `.dcm` / `.dicom` extension.

## Project folder
```
<name>.odontary/
├── project.db                 SQLite database
├── images/
│   ├── original/<aa>/<sha256>.<ext>   untouched copies, content-addressed
│   └── derived/<sha256>.png           display derivatives (DICOM)
└── backups/                   project-<UTC timestamp>.db, pre-restore-*.db
```
All paths stored in the database are relative to the project folder.

## Annotation and export formats
Not implemented. Planned: normalized-coordinate boxes, YOLO, structured JSON, CSV, dataset manifest (Phase 4); COCO and Pascal VOC later.

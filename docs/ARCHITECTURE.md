# Architecture

Native C++20 application using Qt 6 Widgets. Dependencies point inward.

```
presentation  →  application  →  domain
                      ↓             ↑
                 infrastructure ────┘
```

| Layer | Path | Responsibility |
|---|---|---|
| domain | `src/domain` | Plain data types and rules: `ImageRecord`, `ImportResult`, `QualityStatus`, FDI tooth model (`Tooth`), `BoundingBox`/`Geometry`, `Annotation` and its validation. No widgets, no SQL. |
| infrastructure | `src/infrastructure` | `Database` (Qt SQL/SQLite, migrations, backup), `Hashing` (SHA-256), `DicomReader` (DCMTK, optional), `ImageImporter`, `AnnotationRepository` (annotations, revisions, tooth status), `ReviewRepository` (users, image workflow, reviews). |
| application | `src/application` | `ProjectService`: create/open/close projects, import orchestration, image queries, backup and restore. `AnnotationService`: annotation create/update/remove with in-memory undo and redo and a pluggable edit guard. `ReviewService`: users and roles, assignment, submission, review decisions, reviewer edits, adjudication, approval and reopening, permission and independence rules (`actionsFor`), reference labels. |
| presentation | `src/presentation` | `MainWindow`; `ImageViewer` (QGraphicsView with draw/select tools, rotation and adjustments) and `AnnotationBoxItem` (selectable, movable, resizable box overlay in image-pixel coordinates); `AnnotationPanel`; `DentalChart`; `AdjustmentsPanel` and `ImageAdjustments`; `ReviewPanel`; `UsersDialog`, `AssignDialog` and `DisagreementsDialog`; `AboutDialog`; `Theme`. |
| app | `app/main.cpp` | Entry point, splash screen, command line. |

CMake targets: `odontary_core` (domain + infrastructure + application), `odontary_ui` (presentation), `odontary` (executable), `odontary_tests`.

## Key decisions
- Images live on the filesystem under the project folder; the database stores relative paths and metadata ([ADR 0002](adr/0002-sqlite-local-project-storage.md)).
- Originals are copied content-addressed (`images/original/<sha[0:2]>/<sha256>.<ext>`) and are never modified. Derivatives (display PNGs for DICOM) live in `images/derived/`.
- Import is transactional per image: the file copy is rolled back if the database insert fails.

## Annotation coordinates
The scene uses image pixels as units, so annotation boxes live in image coordinates. Zoom, pan and 90° rotation are view transforms and never touch stored geometry. When saving, pixel rectangles are converted to normalized coordinates with `BoundingBox::fromPixels`, which clamps to the image.

## Who may do what
`ReviewService::actionsFor(user, image)` is the single place that decides what a user can do on an image (edit mode, submit, review, adjudicate, approve, return, reopen, assign). The main window only displays and calls it; `AnnotationService` consults the same rules through an edit guard, and approved images are additionally locked by database triggers. See [ADR 0007](adr/0007-review-workflow-and-local-identity.md).

## Known limitations
- Import runs on the UI thread with a cancelable progress dialog (UI stays responsive via event processing). A worker thread is planned.
- The viewer decodes the full image into a `QPixmap`; very large images are bounded by memory and Qt's image allocation limits.
- There is no dependency injection framework; `ProjectService` is constructed by `MainWindow`. Interfaces will be extracted when a second implementation exists.

# Annotation protocol

> **Status: annotation workstation implemented (single local user, bounding boxes).** The rules below on states, geometry, FDI numbering, revisions and undo/redo are implemented and tested from the domain layer through the user interface. Review, adjudication and approval (Phase 3) are not implemented. Clinical definitions of each class still need to be supplied and reviewed by dental specialists before annotation is used for research datasets.

## Principles
- Odontary records what an annotator asserts; it never decides clinically.
- A finding has one of three states: **present**, **absent**, **uncertain / not assessable**. An absent finding is never stored as a zero-area box.
- Geometry is stored in normalized image coordinates with the original image dimensions retained.
- Tooth identity (FDI numbering) is stored separately from disease geometry.
- AI predictions, initial human annotations and finalized reference labels are different records. A prediction is never promoted to ground truth automatically.

## Initial classes
Caries, impacted tooth, periapical lesion. Operational definitions (radiographic criteria, size thresholds, handling of overlapping findings) are **to be provided by the clinical lead** and recorded here before annotation starts.

## Implemented rules
- Present requires a valid bounding box inside the image; absent must have none; uncertain may have one. Enforced in code and by database constraints.
- Boxes are stored as normalized (0..1) top-left x, y, width, height together with the image's original pixel size. Boxes dragged outside the image are clamped by `BoundingBox::fromPixels`.
- Tooth numbers are the 32 permanent FDI numbers; the quadrant is derived from the tooth and must agree with it if both are given.
- Several findings may share a tooth. Tooth status (present, missing, uncertain, not assessable) is stored separately from findings.
- Every change creates a revision snapshot with actor and time; removal is a soft delete that can be undone. Edits use optimistic revision checks.
- Undo and redo are per session (in memory); the persistent record is the revision history.

## Workflow (planned)
1. Annotator labels the image.
2. An independent reviewer accepts, rejects or edits each annotation and comments.
3. Disagreements are tracked and adjudicated.
4. Approved images become eligible for datasets.

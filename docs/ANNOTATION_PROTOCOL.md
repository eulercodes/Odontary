# Annotation protocol

> **Status: planned.** Annotation is not implemented in 0.1.0. This document fixes the labeling rules that Phase 2 will implement so that clinical definitions are agreed before the tooling exists. It must be reviewed by dental specialists before use.

## Principles
- Odontary records what an annotator asserts; it never decides clinically.
- A finding has one of three states: **present**, **absent**, **uncertain / not assessable**. An absent finding is never stored as a zero-area box.
- Geometry is stored in normalized image coordinates with the original image dimensions retained.
- Tooth identity (FDI numbering) is stored separately from disease geometry.
- AI predictions, initial human annotations and finalized reference labels are different records. A prediction is never promoted to ground truth automatically.

## Initial classes
Caries, impacted tooth, periapical lesion. Operational definitions (radiographic criteria, size thresholds, handling of overlapping findings) are **to be provided by the clinical lead** and recorded here before annotation starts.

## Workflow (planned)
1. Annotator labels the image.
2. An independent reviewer accepts, rejects or edits each annotation and comments.
3. Disagreements are tracked and adjudicated.
4. Approved images become eligible for datasets.

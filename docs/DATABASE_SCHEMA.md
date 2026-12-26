# Database schema

SQLite, accessed through Qt SQL. `PRAGMA foreign_keys = ON` and `synchronous = FULL` are set on every connection. The schema version is stored in `PRAGMA user_version`. Migrations run in a transaction at open time; a database with a newer version than the application supports is rejected.

## Version 1
| Table | Purpose | Used by 0.1.0 |
|---|---|---|
| `project_meta` | key/value project metadata (`name`, `created_at`, `created_with`) | yes |
| `images` | one row per imported image: `sha256` (unique), names, format, relative paths, dimensions, size, quality, `dicom_identifiers_present`, `burned_in_text_reviewed`, `imported_at`, optional `study_id` | yes |
| `audit_log` | append-only record of `create` and `import` actions with UTC time and actor | yes |
| `users` | annotators/reviewers (roles: annotator, reviewer, adjudicator, admin) | schema only |
| `patients` | pseudonymous patients | schema only |
| `studies` | studies linked to patients; images reference them | schema only |

Images are currently imported without a study or patient (`study_id` is NULL). Patient-level dataset splitting (Phase 4) requires patient assignment, which has no interface yet.

Review, dataset, split and prediction tables will arrive as new migrations in the phases that implement them.

## Version 2 (annotation foundation)
| Table | Purpose |
|---|---|
| `annotations` | One row per annotation: `image_id`, `category` (caries, impacted_tooth, periapical_lesion), optional `tooth_fdi` (the 32 permanent FDI numbers) and `quadrant`, `status` (present, absent, uncertain), `geometry_kind` + `geometry_json` (normalized bounding box `{x,y,w,h}` in 0..1), `confidence`, `notes`, `annotator`, original `image_width`/`image_height`, timestamps, `revision`, soft-delete flag `deleted`. |
| `annotation_revisions` | Immutable JSON snapshot for every create, update, delete and restore, with `changed_by` and `changed_at`; unique per `(annotation_id, revision)`. |
| `tooth_status` | Per-image tooth state (present, missing, uncertain, not_assessable), one row per `(image_id, tooth_fdi)`. A tooth with no row has not been assessed. |

Database `CHECK` constraints enforce, independently of application code: an `absent` annotation has no geometry, a `present` annotation has geometry, FDI numbers are valid, and category/status/confidence values are from the allowed sets. Annotations are never physically deleted; removal sets `deleted = 1` and records a revision.

## Version 3 (review workflow)
| Object | Purpose |
|---|---|
| `users` (existing) | Now used. Migration 3 adds an administrator `local-user` if missing. Roles: annotator, reviewer, adjudicator, admin. |
| `image_workflow` | One row per image once it is assigned or submitted (no row means unassigned): `annotator_id`, `reviewer_id`, `status` (unassigned, assigned, submitted, in_review, returned, approved), `approved_by`, `approved_at`. Constraints: annotator and reviewer differ; an approved row has an approver and time. |
| `reviews` | Append-only review decisions: `annotation_id`, `annotation_revision`, `decision` (accepted, rejected, edited, adjudicated_accepted, adjudicated_rejected), `reviewer` (username), `comment`, `created_at`. A rejection must have a non-empty comment. The current review status of an annotation is derived from the latest decision made on its current revision. |

Triggers enforce, regardless of application code: annotations and tooth status of an approved image cannot be inserted or updated (`Image is approved and locked`); `reviews`, `annotation_revisions` and `audit_log` cannot be updated or deleted.

## Backups
`VACUUM INTO` produces a consistent copy. Restoring validates that the backup opens and migrates, keeps the current database as `backups/pre-restore-*.db`, then swaps files.

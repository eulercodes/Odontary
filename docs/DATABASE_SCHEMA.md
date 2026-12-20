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

Annotation, revision, review, dataset, split and prediction tables will arrive as new migrations in the phases that implement them.

## Backups
`VACUUM INTO` produces a consistent copy. Restoring validates that the backup opens and migrates, keeps the current database as `backups/pre-restore-*.db`, then swaps files.

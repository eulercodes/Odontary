# Privacy and security

Odontary is a research and dataset engineering tool, not a diagnostic system, and has no regulatory approval.

## Principles
- Offline by default: the application contains no network code, telemetry or update checks.
- No patient data in Git, CI or logs. Tests use synthetic images only.
- Exception, maintainer-approved: one sample panoramic radiograph (`assets/samples/sample-opg.png`) is used for banners and screenshots. Its source, license and consent status are unverified and recorded in `assets/samples/README.md`; it should be replaced or cleared.
- Original images are preserved, never silently overwritten.

## Implemented
- All data stays in the local project folder.
- Application code does not write image names, hashes or DICOM values to logs.
- DICOM identifying tags (patient name, ID, birth date, address, other patient names, institution, referring and performing physician, operator, accession number) are detected and the image is flagged. The tag values are not stored in the database.
- A burned-in text review flag exists per image (always pending in 0.1.0).
- Audit log for project creation, image import, annotation changes, user and role changes, assignment, submission, review decisions, approval and reopening, each with actor and time.
- Failed imports remove any files they copied.

## Not implemented / limitations
- **No de-identification.** Odontary does not remove DICOM tags or pixel text. Even a future metadata-removal feature will not guarantee complete de-identification; images may contain burned-in identifiers.
- The original file name is stored in the database and shown in the UI; it may itself contain identifiers.
- Original DICOM files copied into the project retain all their tags.
- Project folders are not encrypted. Use disk encryption and OS access controls.
- **No authentication.** Users are identity records chosen from a list, with no passwords; they attribute work and enforce independent review for honest workflows but do not protect against someone who can open the project. Use OS permissions and disk encryption. Review decisions, annotation revisions and the audit log are append-only in the database, but a person with direct file access can still replace the whole file.
- Only one person should have a project open at a time; there is no multi-user locking, and sharing a project folder over a network drive is unsupported.
- Temporary files: none are created except a short-lived verification copy of a backup inside `backups/`.

## Reporting
See [SECURITY.md](../SECURITY.md).

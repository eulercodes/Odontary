# User guide (version 0.1.0)

## Projects
- **File → New Project…**: enter a name, then choose a parent folder. Odontary creates `<name>.odontary/`. It refuses to overwrite an existing folder. Characters invalid in file names are replaced by `_`.
- **File → Open Project…**: choose a `.odontary` folder (or its `project.db`).
- **File → Close Project**.
- A project path can also be passed on the command line: `odontary path/to/Study.odontary`.

## Importing images
**File → Import Images…**, **Import Folder…** (recursive; picks `.png .jpg .jpeg .tif .tiff .dcm`), or drag files and folders onto the window.

For each file Odontary computes a SHA-256 hash, skips content that is already in the project (even under a different name), checks that the image decodes, copies it into the project, verifies the copy, and records metadata. The original file you selected is never modified.

A summary dialog lists duplicates and failures. Corrupt or unsupported files are rejected and leave no files or database rows behind.

DICOM: uncompressed, single-frame, monochrome images are supported. Identifying tags (patient name, ID, birth date, institution, etc.) are detected and flagged; **they are not removed**. A display PNG is derived into `images/derived/`.

## Viewing
Select an image in *Image Repository*. Mouse wheel zooms, drag pans. **View → Fit to Window** (Ctrl+0), **Original Size** (Ctrl+1), zoom in/out. The *Image Properties* dock shows dimensions, size, SHA-256, quality status and the burned-in-text review state.

**Quality status** is a simple heuristic (too dark, too bright, low contrast, low resolution: long side under 1000 px). It is not a clinical assessment.

**Burned-in text review** is always *pending* in this version: inspect images yourself for identifying text before sharing. No tool yet records the review.

## Backup
**File → Back Up Project Database** writes a consistent copy of the database to `backups/`. Image files are not duplicated (they are content-addressed and never modified). **Restore Database Backup…** replaces the database after validating the backup; the previous database is kept in `backups/`.

## Themes
**View → Theme**: dark or light, remembered between sessions.

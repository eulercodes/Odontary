# User guide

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

## Annotating (Phase 2)
Select an image first; annotations always belong to the image shown in the viewer.

**Tools** (toolbar or Edit menu): **Select / Edit** (V) and **Draw Box** (B). In Select mode, click a box to select it, drag inside it to move it, drag an edge or corner handle to resize it, and drag empty space to pan. In Draw mode, drag on the image to create a box; existing boxes are not editable in this mode so you can draw inside or over them. Boxes cannot leave the image, and drags smaller than 4 pixels are ignored.

**New findings** (top of the *Annotations* dock): choose the category for the next box: caries, impacted tooth or periapical lesion. If a tooth is selected in the *Dental Chart*, new findings are assigned to it.

**Mark absent / Mark uncertain** record a finding with no region (for the selected category and tooth). An absent finding never has a box.

**Editing details**: select an annotation in the list or on the image, change category, status, tooth, confidence or notes, then **Apply changes**. Changing the status of a boxed finding to *Absent* is rejected with a message; delete the box or use *Mark absent* instead.

**Delete** (Del key or button) hides the annotation; its history is kept. **Undo** (Ctrl+Z) and **Redo** (Ctrl+Shift+Z or Ctrl+Y) cover create, edit, move, resize and delete for the current session. Undo history is cleared when the project is closed; the stored revision history is not.

**Dental chart** (FDI, patient's right on the left): click a tooth to filter the annotation list to it and fade other boxes; click it again, or empty space, to clear. The badge shows how many findings reference the tooth. Right-click a tooth to set its status for the current image: present, missing, uncertain or not assessable. Teeth you have not marked are shown as not yet assessed.

**Image Adjustments** (tab next to *Image Properties*): brightness, contrast, gamma, invert and 90° rotation. These change only how the image is displayed; they are not saved, and they never change the image files or the stored box coordinates. Reset restores defaults.

Annotations are saved to the project database immediately. There is no separate save step.

**Limits in this version**: bounding boxes only; clinical definitions of each category are not yet specified (see the annotation protocol). Which of these actions you may perform depends on your role and the image's review state (see the team workflow section).

## Team review workflow (Phase 3)
**Identity, not security.** *Review → Users…* manages project-local identity records (username, name, one role). *Review → Sign in as…* chooses who you are; the status bar shows it. There are no passwords: anyone who can open the project folder can pick any user. New projects and upgraded 0.1.x projects contain an administrator named `local-user`, and a project with only that user works as before for single-person annotation.

**Roles.** *Annotator*: annotates. *Reviewer*: reviews and approves. *Adjudicator*: reviews, resolves disagreements, reopens approved images. *Administrator*: manages users and assignments and may also annotate and review. Only administrators can add users or change roles; the last administrator cannot be demoted.

**Independence.** Nobody can review, adjudicate or approve an image they annotated, and an adjudicator cannot resolve a rejection they made themselves. A one-person project therefore cannot approve its own images; that is intentional.

**Typical flow** (*Review* tab next to *Image Properties*):
1. An administrator uses **Assign…** to set the annotator and, optionally, an independent reviewer. Unassigned images can be annotated by any annotator or administrator.
2. The annotator annotates, then **Submit for review**. An image needs at least one annotation to be submitted; if nothing was found, record absent findings explicitly. After submission the annotator can no longer change the image.
3. The reviewer selects each annotation and chooses **Accept** or **Reject**. Rejecting requires a written reason in the comment box. The reviewer may also correct an annotation (change fields in the Annotations panel, or move or resize its box); that is recorded as an edit by the reviewer, with the original kept in the revision history. A reviewer's edit counts as accepted but is listed as a disagreement.
4. A rejected annotation is *disputed*. An adjudicator or administrator selects it and chooses **Adjudicate: keep** (the annotation stands) or **Adjudicate: exclude**, with a reason. Alternatively the reviewer can **Return to annotator** with a comment; annotations the annotator changes become pending again, unchanged ones keep their decisions.
5. When every annotation is accepted, edited-and-accepted or adjudicated, **Approve image** becomes available (its tooltip lists what is blocking it). Approved images are locked: nobody can change their annotations or tooth statuses, and the database refuses such changes.
6. An adjudicator or administrator can **Reopen approved image** with a reason, which returns it to the annotator.

The *Workflow* column in the image list and the *Review* column in the annotation list show the current state. **Review → Disagreements…** lists every annotation that was rejected, edited by a reviewer or adjudicated, with the last decision, who made it and why.

The accepted, edited-and-accepted and adjudicated-keep annotations of an approved image are its reference labels. Dataset creation and export (Phase 4) are not implemented yet.

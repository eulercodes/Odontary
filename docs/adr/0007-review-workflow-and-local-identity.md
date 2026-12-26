# ADR 0007: Review workflow and local identity

Status: accepted

## Context
Phase 3 needs independent review, disagreement tracking, adjudication and image approval, with a trustworthy record of who did what. Odontary has no server and no authentication.

## Decisions
- **Identity, not security.** Users are project-local identity records (username, display name, role). Anyone who can open the project folder can choose any user. This records attribution for research workflows; it is not access control. Protect projects with OS permissions and disk encryption.
- **Roles.** annotator, reviewer, adjudicator, admin. Annotators annotate; reviewers review and approve; adjudicators additionally resolve disagreements; admins manage users and assignments and may also annotate and review. Each user has exactly one role.
- **Independence.** A person can never review, adjudicate or approve an image they annotated. An adjudicator must also differ from the reviewer whose rejection is being adjudicated. This is checked against every annotator of the image, not only the assigned one.
- **Image workflow.** unassigned, assigned, submitted, in_review, returned, approved. An image cannot be submitted without at least one annotation, so "no findings" must be stated explicitly (absent findings) and is never implied by emptiness.
- **Review decisions are tied to an annotation revision.** A decision applies only to the revision it was made on. Editing an annotation creates a new revision that is pending again; unchanged annotations keep their decisions.
- **Decision types.** accepted, rejected (requires a reason), edited (the reviewer changed the annotation and accepts their version; recorded as a disagreement but not blocking), adjudicated accepted (upholds the annotation) and adjudicated rejected (excludes it).
- **Approval** requires every annotation to be resolved (accepted, edited-and-accepted, or adjudicated). Approved images are locked, enforced by database triggers as well as in code; reopening needs an adjudicator or admin and a reason.
- **Reference labels** are the accepted or adjudicated-accepted annotations of approved images. Nothing else, including any future model prediction, becomes a reference label without an explicit human decision (see ADR 0005).
- **Integrity.** Reviews, annotation revisions and the audit log are append-only (database triggers).

## Consequences
A one-person project cannot review its own work; this is intentional. Existing projects get a default `local-user` admin on migration. There is no password, no user deletion and no multi-process locking yet.

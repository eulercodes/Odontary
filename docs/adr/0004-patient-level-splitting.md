# ADR 0004: Patient-level dataset splitting

Status: accepted (implementation planned for Phase 4)

Decision: Train/validation/test splits are assigned per pseudonymous patient so all images of a patient land in one split, using a recorded random seed and manifest. The clinical test set is never silently rebalanced; any sampling decision is recorded.
Consequence: Images need a patient assignment (the `patients` and `studies` tables exist; no interface yet). Exports must validate against leakage.

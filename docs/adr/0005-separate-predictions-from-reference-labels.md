# ADR 0005: Separate AI predictions from clinical reference labels

Status: accepted (implementation planned for Phases 3 and 5)

Decision: Model predictions, initial human annotations and finalized reference labels are stored as distinct records. A prediction only influences reference data through an explicit, audited human action.

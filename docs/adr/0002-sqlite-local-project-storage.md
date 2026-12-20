# ADR 0002: SQLite and local project folders

Status: accepted

Decision: Each project is a folder holding `project.db` (SQLite via Qt SQL) and images on the filesystem. The database stores relative paths and the SHA-256 of every image. Schema changes go through numbered migrations tracked with `PRAGMA user_version`.
Consequences: Portable, offline, easy to back up (`VACUUM INTO`). Single-writer; a future shared database needs a new persistence implementation behind the application layer (not yet abstracted).

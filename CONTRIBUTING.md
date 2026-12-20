# Contributing to Odontary

## License
By contributing you agree that your contributions are licensed under the Apache License 2.0 (see `LICENSE`).

## Never commit patient data
No real radiographs, DICOM files, project folders or screenshots containing patient information. Tests use synthetic images and fictional metadata only.

## Development environment
Follow [docs/BUILDING.md](docs/BUILDING.md). Requirements: C++20 compiler, CMake 3.21+, Qt 6.4+ (Widgets, SQL), optional DCMTK, GoogleTest (found on the system or fetched at a pinned version).

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
QT_QPA_PLATFORM=offscreen ctest --test-dir build --output-on-failure
```

## Branches
`feature/<short-name>`, `fix/<short-name>`, `docs/<short-name>`. Open pull requests against `main`.

## Coding standards
- C++20, RAII and smart pointers, const correctness, explicit ownership.
- Keep layers separate: `domain` has no Qt Widgets or SQL; `presentation` never touches SQL directly.
- Return errors with useful messages; never swallow failures.
- Do not write patient identifiers to logs or error messages.
- Format with `clang-format` using the repository `.clang-format`.

## Commits
Conventional style: `feat:`, `fix:`, `docs:`, `test:`, `refactor:`, `build:`, `ci:`. Keep commits small and focused.

## Pull requests
Fill in the template. CI must pass on all platforms. A pull request that changes behaviour must include tests and documentation updates.

## Testing
Every feature needs a testable behaviour covered by `tests/`. Use `tests/TestSupport.*` to generate synthetic images.

## Documentation
Document only what exists. Future work belongs in `ROADMAP.md`, never described as implemented.

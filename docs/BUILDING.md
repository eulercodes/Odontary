# Building Odontary

## Requirements
- C++20 compiler (GCC 11+, Clang 14+, MSVC 2022)
- CMake 3.21+
- Qt 6.4 or newer: Core, Gui, Widgets, Sql with the SQLite driver; TIFF support needs Qt's image formats plugins
- DCMTK 3.6.x (optional; without it DICOM import reports "unavailable")
- GoogleTest (system package, otherwise fetched at v1.14.0 when configuring)

**Qt version policy:** the minimum is Qt 6.4 (the version available on Ubuntu 24.04 and used for local verification). CI workflows for Windows and macOS request Qt 6.5.3 LTS.

## Verification status
| Platform | Toolchain | Status |
|---|---|---|
| Ubuntu 24.04 x86_64 | GCC 13.3, Qt 6.4.2, DCMTK 3.6.7 | Configured, built, 173 of 173 tests pass (verified) |
| Windows 10/11 x86_64 | MSVC 2022, Qt 6.5.3 | Workflow written, not yet run; DICOM disabled in CI |
| macOS arm64 | Apple Clang, Qt 6.5.3, runner `macos-15` | Workflow written (`macos-14` was retired by GitHub), not yet run successfully; DICOM disabled in CI |

## Linux (Ubuntu / Debian)
```bash
sudo apt install cmake ninja-build g++ qt6-base-dev libqt6sql6-sqlite qt6-image-formats-plugins \
                 libgl1-mesa-dev libdcmtk-dev libgtest-dev
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
QT_QPA_PLATFORM=offscreen ctest --test-dir build --output-on-failure
```
Presets: `cmake --preset linux-release && cmake --build --preset linux-release`.

## Windows
Install Visual Studio 2022 (Desktop C++), CMake and Qt 6 (MSVC 2019/2022 64-bit kit). Optionally build DCMTK and pass `-DDCMTK_DIR=...`.
```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DCMAKE_PREFIX_PATH=C:\Qt\6.5.3\msvc2019_64
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
windeployqt --release build\app\Release\odontary.exe
```

## macOS
```bash
brew install cmake ninja qt@6 dcmtk
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=$(brew --prefix qt@6)
cmake --build build
macdeployqt build/app/odontary.app -dmg
```

## CMake options
| Option | Default | Meaning |
|---|---|---|
| `ODONTARY_BUILD_TESTS` | ON | Build the test suite |
| `ODONTARY_WITH_DCMTK` | ON | Enable DICOM import if DCMTK is found (otherwise a warning is printed) |

## Packaging
Only CI-built deployable folders and the macOS DMG are produced so far. Linux AppImage and signed installers are not implemented.

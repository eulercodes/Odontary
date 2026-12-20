# FAQ

**Does Odontary diagnose anything?** No. It is a research and dataset engineering tool.

**Can I annotate images yet?** Not in 0.1.0. See the roadmap.

**Does it send data anywhere?** No. It has no network functionality.

**DICOM import says it was built without DCMTK.** Install DCMTK development files and reconfigure with CMake.

**DICOM import fails with a decoding error.** Only uncompressed, single-frame, monochrome DICOM is supported.

**TIFF import fails.** Install Qt's image format plugins (`qt6-image-formats-plugins` on Debian/Ubuntu).

**Why was my image reported as a duplicate?** The file content has an identical SHA-256 to an existing image, regardless of its name.

**"Project was created by a newer Odontary version".** Open the project with a newer build.

**Qt reports it cannot find the platform plugin when running tests.** Set `QT_QPA_PLATFORM=offscreen`.

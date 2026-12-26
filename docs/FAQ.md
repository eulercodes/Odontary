# FAQ

**Does Odontary diagnose anything?** No. It is a research and dataset engineering tool.

**Can I annotate images and review other people's work?** Yes: bounding-box annotation, review, adjudication and approval are implemented. Dataset export is not; see the roadmap.

**Why can't I approve my own images?** Reviewers, adjudicators and approvers must be different people from the image's annotators. Add a second user under Review → Users…

**Are users secure accounts?** No. They are identity records without passwords; protect projects with operating-system permissions.

**Does it send data anywhere?** No. It has no network functionality.

**DICOM import says it was built without DCMTK.** Install DCMTK development files and reconfigure with CMake.

**DICOM import fails with a decoding error.** Only uncompressed, single-frame, monochrome DICOM is supported.

**TIFF import fails.** Install Qt's image format plugins (`qt6-image-formats-plugins` on Debian/Ubuntu).

**Why was my image reported as a duplicate?** The file content has an identical SHA-256 to an existing image, regardless of its name.

**"Project was created by a newer Odontary version".** Open the project with a newer build.

**Qt reports it cannot find the platform plugin when running tests.** Set `QT_QPA_PLATFORM=offscreen`.

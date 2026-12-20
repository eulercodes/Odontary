# ADR 0001: Native Qt Widgets rather than web or QML

Status: accepted

Context: Annotation workflows are dense, keyboard-driven and run for hours on large images; patient data must stay local.
Decision: C++20 with Qt 6 Widgets. No Electron or browser frontend. `QGraphicsView` for the image workspace.
Consequences: Excellent performance and a mature docking model; UI styling needs more effort than QML; Qt licensing must be considered for distribution.

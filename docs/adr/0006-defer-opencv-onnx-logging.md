# ADR 0006: Defer OpenCV, ONNX Runtime and a logging library

Status: accepted

Context: The master brief lists OpenCV, ONNX Runtime and spdlog. The 0.1.0 features (decode, hash, view, quality heuristic) are fully covered by Qt and DCMTK, and no feature uses the others yet.
Decision: Do not link them until a feature needs them (OpenCV with image adjustments or segmentation, ONNX Runtime in Phase 5). Until then, the application writes no logs, which also avoids leaking identifiers; when logging is added it will use Qt logging categories unless spdlog is justified.

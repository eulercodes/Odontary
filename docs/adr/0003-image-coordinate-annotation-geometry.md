# ADR 0003: Image-coordinate annotation geometry

Status: accepted (implementation planned for Phase 2)

Decision: Annotations are stored in normalized image coordinates together with the original image width and height. Viewport transforms (zoom, pan, rotation, inversion) never alter stored geometry. The geometry type is an interface so polygons and masks can be added.
Already in effect: the viewer applies transforms only to the view, never to image data.

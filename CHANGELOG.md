# Changelog

## 0.2.0
- **Black box**: a see-through black frame around the picture with the data on it, with its opacity. It uses the room the viewport has around the picture and, where there is none, lies over its edges; what is under it can still be seen. It replaces *Frame*, which didn't show.
- One typeface, size and weight for every text.
- The data above no longer runs into the viewport's own menu, and the distance no longer touches the edge.
- The panel has its title.

## 0.1.0
First version, for testing. A camera modifier for 3ds Max 2025, 2026 and 2027 that writes the camera's data over its viewport: lens, focus, height, aspect, tilt, roll, pan, camera, scene, frame and timecode, plus distance, speed and drift of an object you pick. It draws inside the viewport's own redraw and doesn't change the camera.

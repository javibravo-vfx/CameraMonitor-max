# Changelog

## 0.5.0
- Lighter on heavy scenes. The object whose speed is shown is evaluated a frame before and after only once per moment, not in every redraw or once per viewport; while playing, dragging the time slider or moving things by hand, never. The camera's parameters and the text size are looked up once.
- About shows what the monitor costs in each redraw on your computer, in milliseconds.
- About is always closed when the panel opens.

## 0.4.3
- New logo, in the black and yellow of Overscan Modifier.

## 0.4.2
- *Smooth* letters are gone: the viewport didn't draw them. The texts use 3ds Max's own letters.
- Text size: Small, which is the right one, or Extra small. Medium and Large are gone.

## 0.4.1
- The text follows the size of the viewport again: the same proportions in a small window and in a maximized one. With *Letters: Smooth* it also keeps its look.

## 0.4.0
- **Letters**: *Smooth* draws the texts with their true outlines, all with the same height, weight and spacing. 3ds Max's own viewport text fits each letter to the pixel grid, which made some smaller than others. There are four ways of doing it for now, to see which one the viewport honours; *Max* is what there was.

## 0.3.2
- New logo: the monitor with its black box, its data and a red dot.

## 0.3.1
- The text has the same size, and so the same letters, in a small viewport and in a maximized one. Small is the size of Max's own viewport menu.
- No shadow under the text while the black box is on: it blurred the small letters.

## 0.3.0
- Texts keep their size and their place while the camera moves or is animated. They used to shrink and grow with the length of the values.
- **Text size**: Small (new default, half of what it was), Medium or Large. The box follows it.
- **Auto Safe Frame**: the black box also covers around the picture. Max's Safe Frame can't be painted around, so it is turned off where the picture is the same without it, and on where it is needed to see the whole frame.
- **Sensor** width in mm: the camera's own (Physical, V-Ray), or Render Setup's aperture for a standard camera.
- **About** rollout, closed, with the version, GitHub and updates. New logo.
- Panel: *Opacity* and *Lens* are no longer cut.

## 0.2.0
- **Black box**: a see-through black frame around the picture with the data on it, with its opacity. It uses the room the viewport has around the picture and, where there is none, lies over its edges; what is under it can still be seen. It replaces *Frame*, which didn't show.
- One typeface, size and weight for every text.
- The data above no longer runs into the viewport's own menu, and the distance no longer touches the edge.
- The panel has its title.

## 0.1.0
First version, for testing. A camera modifier for 3ds Max 2025, 2026 and 2027 that writes the camera's data over its viewport: lens, focus, height, aspect, tilt, roll, pan, camera, scene, frame and timecode, plus distance, speed and drift of an object you pick. It draws inside the viewport's own redraw and doesn't change the camera.

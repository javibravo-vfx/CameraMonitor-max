<img src="assets/logo.png" width="96" alt="Camera Monitor logo">

# Camera Monitor

**Your camera's data over its viewport, for previz in 3ds Max 2025, 2026 and 2027.** A native camera modifier.

<img src="docs/layout.png" width="560" alt="Layout of the data over a 16:9 render, a 2.39 render and a taller viewport (drawing of the layout, not a capture of 3ds Max)">

*Drawing of the layout, not a capture of 3ds Max.*

## Install

Use **Studio Installer**, or its *Install from ZIP* with the ZIP of the [latest release](https://github.com/javibravo-vfx/CameraMonitor-max/releases/latest). Close 3ds Max first. If you copied a `CameraMonitor*.dlm` into a plugins folder by hand, remove it: don't load two copies.

## Use

1. Select a camera and add **Camera Monitor** from the Modifier List.
2. Look through it. **Auto Safe Frame** turns Max's Safe Frame on only when the viewport needs it to show the whole frame.
3. For km/h, distance and drift: **Pick object**, and set **Front** to the local axis that points to its front.

**Black box** is a see-through frame around the picture; set its opacity, or turn it off to leave only the data. **Aspect** is for a film framed at another aspect than its render (0 = the render's).

Early version: test on a copy of your scene.

[Changelog](CHANGELOG.md) · [MIT License](LICENSE)

Created by **Javi Bravo**. 3ds Max is a trademark of Autodesk, Inc.

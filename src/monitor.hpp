// Camera Monitor core: numbers and layout. No 3ds Max here, so it is tested and drawn on its own.
// The plug-in only turns the list of items into viewport calls.
#pragma once
#include <functional>
#include <string>
#include <vector>
namespace monitor {
struct Vec { double x = 0, y = 0, z = 0; };
struct Angles { double pan = 0, tilt = 0, roll = 0; };
// right/up/back: axes of the camera in world (it looks along -back). Pan clockwise from +Y, tilt + up, roll + to its right.
Angles angles(Vec right, Vec up, Vec back);
double kmh(Vec a, Vec b, double seconds, double metresPerUnit);
// Angle between where the nose points and where it goes, from above. false: almost still.
bool drift(Vec a, Vec b, Vec nose, double speedKmh, double& degrees);
std::wstring timecode(int frame, double fps);
std::wstring aspectName(double aspect);

struct Rect { double x = 0, y = 0, w = 0, h = 0; };
Rect fit(double w, double h, double aspect);

struct Data {
 std::wstring camera, scene;
 double lens = 0, sensor = 0, focus = 0, height = 0, distance = 0; // mm, metres (0: not there)
 bool hasFocus = false, hasObject = false, hasDrift = false;
 Angles a;
 double speed = 0, drift = 0, fps = 24, aspect = 16.0 / 9;
 int frame = 0;
};
struct Options {
 bool box = true, camera = true, sensor = true, angles = true, height = true, speed = true, time = true, scene = true;
 bool level = false, thirds = false, cross = false, imperial = false;
 double text = 0.0105;     // height of the text, as a part of the picture's width: the same look in a small viewport and in a big one
 bool safeFrame = true;    // the viewport shows Max's Safe Frame: the whole picture fits in it. Without it the picture is as wide as the viewport
 double framing = 0; // aspect the shot is framed for, 0 = the render's
 double menuW = 0, menuH = 0; // Max's own menu at the top left of the viewport, in pixels: the top row stays clear of it
};
// Box: black at the opacity the user chose, over the edges of the picture.
enum class Ink { Box, Black, White, Dim, Green, Amber, Soft };
struct Item {
 enum Kind { Fill, Line, Text } kind;
 double x0, y0, x1, y1; // text: x0 = left edge, y0 = baseline
 Ink ink;
 int points = 0; std::wstring text;
};
using Measure = std::function<double(const std::wstring&, int points)>; // width in pixels
// w × h: the viewport in pixels. dpi: pixels per inch of the text.
std::vector<Item> layout(double w, double h, const Data&, const Options&, const Measure&, double dpi = 96);
}

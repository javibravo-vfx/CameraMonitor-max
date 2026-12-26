#include "monitor.hpp"
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cwchar>
using namespace monitor;
static int bad = 0;
#define OK(c) do { if (!(c)) { std::printf("FAIL %d: %s\n", __LINE__, #c); ++bad; } } while (0)
static bool near(double a, double b, double e = 1e-6) { return std::abs(a - b) < e; }
// close to Tahoma's
static double width(const std::wstring& t, int p) {
 double w = 0; for (wchar_t c : t) w += c == L'M' || c == L'W' ? 0.85 : c == L'm' ? 0.84 : wcschr(L"iljI.,: /", c) ? 0.31 : c >= L'A' && c <= L'Z' ? 0.62 : c == L'\u00b0' ? 0.40 : 0.55;
 return w * std::round(p * 96 / 72.0); }
int main(int argc, char** argv) {
 const double s = std::sin(10 / 57.29577951308232), c = std::cos(10 / 57.29577951308232);
 auto a = angles({1,0,0}, {0,0,1}, {0,-1,0}); OK(near(a.pan,0) && near(a.tilt,0) && near(a.roll,0));
 a = angles({0,-1,0}, {0,0,1}, {-1,0,0}); OK(near(a.pan, 90));                 // looks to +X
 a = angles({1,0,0}, {0,-s,c}, {0,-c,-s}); OK(near(a.tilt, 10));                // looks up
 a = angles({c,0,-s}, {s,0,c}, {0,-1,0}); OK(near(a.roll, 10));                 // leans to its right
 OK(near(kmh({0,0,0}, {0,-1000,0}, 1, 0.01), 36));
 double g = 0; OK(drift({0,0,0}, {0,10,0}, {0,1,0}, 50, g) && near(g, 0));
 OK(drift({0,0,0}, {10,10,0}, {0,1,0}, 50, g) && near(g, 45)); OK(!drift({0,0,0}, {0,1,0}, {0,1,0}, 0.2, g));
 OK(timecode(24 * 3661 + 5, 24) == L"01:01:01:05" && timecode(-5, 24) == L"-00:00:00:05");
 OK(aspectName(1920 / 1080.0) == L"16:9" && aspectName(2.39) == L"2.39");
 Data d; d.camera = L"PREVIZ_cam_A"; d.scene = L"ERSO_2500_previz_v012"; d.lens = 35; d.sensor = 36; d.hasFocus = true; d.focus = 8.4; d.height = 1.35; d.hasObject = true;
 d.distance = 8.92; d.a = {47.3, -4.2, 1.8}; d.speed = 72; d.hasDrift = true; d.drift = 17; d.frame = 1042;
 Options o;
 if (argc > 7 && !std::strcmp(argv[1], "dump")) { // W H aspect framing menuW menuH [nobox]: the drawing, for tools/preview.py
  d.aspect = std::atof(argv[4]); o.framing = std::atof(argv[5]); o.menuW = std::atof(argv[6]); o.menuH = std::atof(argv[7]); o.box = true; if (argc > 8) o.text = std::atof(argv[8]); if (argc > 9) o.safeFrame = false;
  for (auto& i : layout(std::atof(argv[2]), std::atof(argv[3]), d, o, width)) {
   std::wstring z = i.text; for (auto& q : z) if (q == 0xb0) q = L'~';
   std::printf("%d\t%.2f\t%.2f\t%.2f\t%.2f\t%d\t%d\t%ls\n", int(i.kind), i.x0, i.y0, i.x1, i.y1, int(i.ink), i.points, z.c_str());
  }
  return 0;
 }
 // Every size and aspect: nothing outside the viewport, one text size, a row's texts apart from each other and from Max's menu.
 for (double W : {480., 960., 1344., 1920., 3840.}) for (double H : {400., 720., 870., 1080., 2000.}) for (double as : {16/9., 2.39, 4/3., 1., 9/16.}) for (double fr : {0., 2.39}) for (double mw : {0., 430.}) for (double k : {0.0105, 0.014, 0.0185}) for (bool sf : {true, false}) {
  d.aspect = as; o.framing = fr; o.level = o.thirds = o.cross = true; o.menuW = mw; o.menuH = mw ? 38 : 0; o.text = k; o.safeFrame = sf;
  auto items = layout(W, H, d, o, width); OK(!items.empty());
  int size = 0; double boxArea = 0;
  for (size_t i = 0; i < items.size(); ++i) { auto& q = items[i];
   OK(q.x0 >= -0.01 && q.y0 >= -0.01 && q.x1 <= W + 0.01 && q.y1 <= H + 0.01 && q.x0 <= W + 1 && q.y0 <= H + 1);
   if (q.kind == Item::Fill && q.ink == Ink::Box) boxArea += (q.x1 - q.x0) * (q.y1 - q.y0);
   if (q.kind != Item::Text) continue;
   size = size ? size : q.points; OK(q.points == size);
   if (W < 1300) continue;
   OK(q.x0 + width(q.text, q.points) <= W + 1);
   if (mw && q.y0 - q.points < 26) OK(q.x0 >= mw);
   if (i + 2 < items.size() && items[i+1].kind == Item::Text && items[i+1].y0 == q.y0 && items[i+1].x0 > q.x0) OK(q.x0 + width(q.text, q.points) <= items[i+1].x0);
  }
  OK(boxArea > 0);
 }
 // Moving the camera changes the numbers and nothing else: same sizes, same labels in the same places, same box.
 o = {}; d.aspect = 16/9.; const auto still = layout(1344, 870, d, o, width);
 for (double v : {0., -9.9, 12.3, -179.9}) { Data q = d; q.a = {std::abs(v) * 2, v / 2, v}; q.height = std::abs(v) * 5; q.focus = std::abs(v) + 0.1; q.distance = std::abs(v) * 4; q.speed = std::abs(v); q.drift = v; q.lens = 20 + std::abs(v) / 3; q.frame = 7;
  const auto now = layout(1344, 870, q, o, width); OK(now.size() == still.size());
  for (size_t i = 0; i < now.size() && i < still.size(); ++i) { OK(now[i].points == still[i].points); if (now[i].kind == Item::Fill || now[i].text == still[i].text) OK(near(now[i].x0, still[i].x0) && near(now[i].y0, still[i].y0) && near(now[i].x1, still[i].x1)); }
 }
 // the same proportions in a small window and in a maximized one
 { o = {}; const auto a = layout(1344, 870, d, o, width), b = layout(2688, 1740, d, o, width); OK(a.size() == b.size());
  for (size_t i = 0; i < a.size() && i < b.size(); ++i) if (a[i].kind == Item::Text) OK(std::abs(b[i].points - 2 * a[i].points) <= 2 && near(b[i].x0 / 2, a[i].x0, 14) && near(b[i].y0 / 2, a[i].y0, 6)); }
 o.box = false; for (auto& i : layout(1344, 870, d, o, width)) OK(i.ink != Ink::Box);
 d.hasObject = false; d.hasFocus = false; o = {}; d.aspect = 16/9.;
 for (auto& i : layout(1920, 1080, d, o, width)) OK(i.text != L"KM/H" && i.text != L"FOCUS");
 auto t0 = std::chrono::steady_clock::now(); size_t n = 0; d.hasObject = true;
 for (int i = 0; i < 20000; ++i) n += layout(3840, 2160, d, o, width).size();
 const double us = std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - t0).count() / 20000;
 std::printf("%d failures; layout %.1f us, %zu items\n", bad, us, n / 20000); return bad != 0;
}

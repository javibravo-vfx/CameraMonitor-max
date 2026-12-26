#include "monitor.hpp"
#include <algorithm>
#include <cmath>
#include <cwchar>
namespace monitor {
namespace {
constexpr double kDeg = 57.29577951308232;
constexpr double kSide = 0.066, kBand = 0.046, kText = 0.0172; // side bands, top and bottom bands, text: parts of the picture's width
struct Cell { std::wstring label, value; Ink ink = Ink::White; };
std::wstring num(double v, int decimals, bool sign = false) {
 if (std::abs(v) < 0.5 * std::pow(10.0, -decimals)) { v = 0; sign = false; } // no "-0.0"
 wchar_t b[64]; std::swprintf(b, 64, sign ? L"%+.*f" : L"%.*f", decimals, v); return b;
}
std::wstring length(double metres, bool imperial) {
 const double v = imperial ? metres / 0.3048 : metres;
 return num(v, std::abs(v) >= 100 ? 0 : imperial || std::abs(v) >= 10 ? 1 : 2) + (imperial ? L" ft" : L" m");
}
}
Angles angles(Vec r, Vec u, Vec b) {
 Angles a;
 a.tilt = std::asin(std::clamp(-b.z, -1.0, 1.0)) * kDeg;
 a.pan = std::fmod(std::atan2(-b.x, -b.y) * kDeg + 360, 360);
 a.roll = std::abs(r.z) + std::abs(u.z) > 1e-9 ? std::atan2(-r.z, u.z) * kDeg : 0;
 return a;
}
double kmh(Vec a, Vec b, double s, double m) {
 return s > 0 ? std::sqrt((b.x-a.x)*(b.x-a.x) + (b.y-a.y)*(b.y-a.y) + (b.z-a.z)*(b.z-a.z)) * m / s * 3.6 : 0;
}
bool drift(Vec a, Vec b, Vec n, double speed, double& deg) {
 const double x = b.x - a.x, y = b.y - a.y;
 if (speed < 1 || std::hypot(x, y) < 1e-9 || std::hypot(n.x, n.y) < 1e-9) return false;
 deg = std::atan2(n.y * x - n.x * y, n.x * x + n.y * y) * kDeg; return true;
}
std::wstring timecode(int frame, double fps) {
 const int base = std::max(1, int(std::lround(fps))), f = std::abs(frame), s = f / base;
 wchar_t b[48]; std::swprintf(b, 48, L"%ls%02d:%02d:%02d:%02d", frame < 0 ? L"-" : L"", s / 3600, s / 60 % 60, s % 60, f % base); return b;
}
std::wstring aspectName(double a) {
 struct N { const wchar_t* t; double v; };
 for (auto& n : {N{L"16:9", 16.0 / 9}, N{L"4:3", 4.0/3}, N{L"1:1", 1}, N{L"9:16", 9.0/16}, N{L"4:5", 0.8}}) if (std::abs(a - n.v) < 0.006) return n.t;
 return num(a, 2);
}
Rect fit(double w, double h, double a) {
 if (w <= 0 || h <= 0 || a <= 0) return {0, 0, std::max(w, 0.0), std::max(h, 0.0)};
 const double rw = w / a <= h ? w : h * a, rh = w / a <= h ? w / a : h;
 return {(w - rw) / 2, (h - rh) / 2, rw, rh};
}
std::vector<Item> layout(double W, double H, const Data& d, const Options& o, const Measure& measure, double dpi) {
 std::vector<Item> out;
 const Rect im = fit(W, H, d.aspect);
 if (W < 160 || H < 90 || im.w < 100 || im.h < 50) return out;
 out.reserve(64);
 auto fill = [&](double x0, double y0, double x1, double y1, Ink c) { if (x1 - x0 > 0.5 && y1 - y0 > 0.5) out.push_back({Item::Fill, x0, y0, x1, y1, c, 0, {}}); };
 auto line = [&](double x0, double y0, double x1, double y1, Ink c) { out.push_back({Item::Line, x0, y0, x1, y1, c, 0, {}}); };

 // Data: what the scene doesn't have isn't there.
 std::vector<Cell> top, foot, left, right;
 if (o.camera) {
  if (d.lens > 0) top.push_back({L"LENS", num(d.lens, std::abs(d.lens - std::round(d.lens)) < 0.05 ? 0 : 1) + L" mm"});
  if (d.hasFocus) top.push_back({L"FOCUS", length(d.focus, o.imperial)});
 }
 if (o.height) top.push_back({L"HEIGHT", length(d.height, o.imperial)});
 top.push_back({L"ASPECT", aspectName(o.framing > 0 ? o.framing : d.aspect)});
 foot.push_back({L"", d.camera});
 if (o.scene && !d.scene.empty()) foot.push_back({L"", d.scene});
 if (o.time) { foot.push_back({L"FRAME", std::to_wstring(d.frame)}); foot.push_back({L"TC", timecode(d.frame, d.fps)}); }
 if (o.angles) {
  left.push_back({L"TILT", num(d.a.tilt, 1, true) + L"\u00b0"});
  left.push_back({L"ROLL", num(d.a.roll, 1, true) + L"\u00b0", std::abs(d.a.roll) >= 0.25 ? Ink::Amber : Ink::White});
  left.push_back({L"PAN", num(d.a.pan, 1) + L"\u00b0"});
 }
 if (o.speed && d.hasObject) {
  right.push_back({L"DIST", length(d.distance, o.imperial)});
  right.push_back({o.imperial ? L"MPH" : L"KM/H", num(o.imperial ? d.speed * 0.621371 : d.speed, 0)});
  const double v = std::abs(d.drift);
  right.push_back({L"DRIFT", d.hasDrift ? num(v, 0) + L"\u00b0" + (v < 0.5 ? L"" : d.drift > 0 ? L" R" : L" L") : L"-", d.hasDrift && v > 8 ? Ink::Amber : Ink::White});
 }

 // One size and one weight for every text (Max draws bold with another typeface): the biggest that fits everywhere.
 const double U = std::max(im.w, im.h * 0.8), sd = U * kSide, bh = U * kBand;

 // The picture, framed at another aspect if asked, and the window the box leaves open. The box takes the room the
 // viewport has around the picture; where there is little or none, it goes over its edge, and it is see-through.
 Rect f = im;
 if (o.framing > 0 && std::abs(o.framing - d.aspect) > 0.01) { f = fit(im.w, im.h, o.framing); f.x += im.x; f.y += im.y; }
 auto edge = [](double room, double band) { return room >= band * 0.75 ? room : band; };
 const double il = edge(f.x, sd), ir = W - il, ib = H - edge(H - f.y - f.h, bh), side = std::min(sd, il), low = std::min(bh, H - ib);
 double it = edge(f.y, bh);

 int pt = std::max(6, int(std::lround(U * kText * 72 / dpi)));
 for (; pt > 6; --pt) {
  double m = 0;
  for (auto* v : {&left, &right}) for (auto& c : *v) m = std::max({m, measure(c.value, pt), measure(c.label, pt)});
  if (m <= side * 0.88) break;
 }
 const double em = pt * dpi / 72;
 auto wide = [&](const std::wstring& t) { return t.empty() ? 0 : measure(t, pt); };
 auto one = [&](const Cell& c) { return (c.label.empty() ? 0 : wide(c.label) + em * 0.45) + wide(c.value); };
 auto need = [&](const std::vector<Cell>& cells) { double n = em * (double(cells.size()) - 1); for (auto& c : cells) n += one(c); return n; };

 if (f.w < im.w || f.h < im.h) {
  fill(im.x, im.y, im.x + im.w, f.y, Ink::Black); fill(im.x, f.y + f.h, im.x + im.w, im.y + im.h, Ink::Black);
  fill(im.x, f.y, f.x, f.y + f.h, Ink::Black); fill(f.x + f.w, f.y, im.x + im.w, f.y + f.h, Ink::Black);
 }
 // The top row: beside Max's menu when it fits there, otherwise under it.
 // A row is as wide as the open window; wider, up to the viewport, when its texts need it (a vertical picture).
 auto half = [&](const std::vector<Cell>& cells) { return std::max((ir - il) / 2, std::min(need(cells) / 2, W / 2 - em * 0.6)); };
 const double mid = (il + ir) / 2, topR = mid + half(top);
 double tx = mid - half(top);
 if (o.menuW > 0 && it - bh < o.menuH) {
  if (topR - o.menuW - em >= need(top)) tx = std::max(tx, o.menuW + em); else it = std::max(it, o.menuH + bh);
 }
 if (o.box) { fill(0, 0, W, it, Ink::Box); fill(0, ib, W, H, Ink::Box); fill(0, it, il, ib, Ink::Box); fill(ir, it, W, ib, Ink::Box); }

 const double pl = std::max(f.x, il), pt0 = std::max(f.y, it), pr = std::min(f.x + f.w, ir), pb = std::min(f.y + f.h, ib);
 if (o.thirds) for (int i = 1; i < 3; ++i) {
  const double x = f.x + f.w * i / 3, y = f.y + f.h * i / 3;
  if (x > pl && x < pr) line(x, pt0, x, pb, Ink::Soft);
  if (y > pt0 && y < pb) line(pl, y, pr, y, Ink::Soft);
 }
 if (o.cross) { const double x = f.x + f.w / 2, y = f.y + f.h / 2, s = U * 0.009; line(x - s, y, x + s, y, Ink::White); line(x, y - s, x, y + s, Ink::White); }
 if (o.level) {
  const double half = std::min(U * 0.23, (pr - pl) * 0.42), c = (pl + pr) / 2, y = pb - U * 0.0215;
  for (int i = -10; i <= 10; ++i) line(c + half * i / 10, y + (i ? U * 0.003 : 0), c + half * i / 10, y + U * (i ? 0.010 : 0.013), i ? Ink::White : Ink::Dim);
  const double x = c + half * std::clamp(d.a.roll, -10.0, 10.0) / 10, k = std::max(1.0, U * 0.002);
  fill(x - k, y, x + k, y + U * 0.013, std::abs(d.a.roll) < 0.25 ? Ink::Green : Ink::Amber);
 }

 auto text = [&](double x, double y, const std::wstring& t, Ink c) { // a dark copy under it, to read over the picture without the box
  if (t.empty()) return;
  out.push_back({Item::Text, x + 1, y + 1, 0, 0, Ink::Black, pt, t}); out.push_back({Item::Text, x, y, 0, 0, c, pt, t}); };
 auto row = [&](double x0, double x1, double yc, std::vector<Cell> cells) {
  while (cells.size() > 1 && need(cells) > x1 - x0) cells.pop_back(); // a tiny viewport
  double sum = 0; for (auto& c : cells) sum += one(c);
  const double gap = cells.size() > 1 ? (x1 - x0 - sum) / (cells.size() - 1) : 0;
  double x = x0;
  for (auto& c : cells) {
   if (!c.label.empty()) { text(x, yc + em * 0.36, c.label, Ink::Dim); x += wide(c.label) + em * 0.45; }
   text(x, yc + em * 0.36, c.value, c.ink); x += wide(c.value) + gap;
  }
 };
 auto column = [&](double xc, const std::vector<Cell>& cells) {
  if (cells.empty()) return;
  const double h = ib - it, step = std::min(h / cells.size(), U * 0.13); double y = it + (h - step * cells.size()) / 2 + step / 2;
  for (auto& c : cells) { text(xc - wide(c.label) / 2, y - em * 0.22, c.label, Ink::Dim); text(xc - wide(c.value) / 2, y + em * 0.98, c.value, c.ink); y += step; }
 };
 row(tx, topR, it - std::min(bh, it) / 2, top); row(mid - half(foot), mid + half(foot), ib + low / 2, foot);
 column(il - side / 2, left); column(ir + side / 2, right);
 return out;
}
}

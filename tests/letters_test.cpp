// Draws a text with the glyph image, as the viewport will, and prints it: to look at the letters in the build's log.
#include "../max/letters.hpp"
#include <chrono>
#include <cstdio>
int main() {
 int bad = 0;
 for (int em : {17, 24, 32}) {
  const auto t0 = std::chrono::steady_clock::now(); const auto f = letters::make(em);
  const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
  if (!f.ok()) { std::printf("FAIL no image\n"); return 1; }
  const std::wstring t = L"LENS 43,5 mm SENSOR"; const int W = int(f.width(t)) + 12, H = f.ch;
  std::vector<int> px(size_t(W) * H, 0);
  f.place(t, 4, f.base, [&](int sx, int sy, int dx, int dy) { for (int y = 0; y < f.ch; ++y) for (int x = 0; x < f.cw; ++x) if (dx + x >= 0 && dx + x < W && dy + y >= 0 && dy + y < H) { int& q = px[size_t(dy + y) * W + dx + x]; q = std::max(q, int(f.alpha[size_t(sy + y) * f.w + sx + x])); } });
  std::printf("em %d: image %dx%d, cell %dx%d, %.0f ms, text %.1f px\n", em, f.w, f.h, f.cw, f.ch, ms, f.width(t));
  long ink = 0;
  for (int y = 0; y < H; ++y) { std::string row = "|"; for (int x = 0; x < W && x < 190; ++x) { const int v = px[size_t(y) * W + x]; ink += v; row += " .:-=+*#%@"[v * 9 / 255]; } if (em == 17 || em == 24) std::printf("%s\n", row.c_str()); }
  if (ink < 255 * em * 8) { std::printf("FAIL no ink\n"); ++bad; }
  // the flat letters stand on the baseline and reach the same height
  auto extent = [&](wchar_t c) { const auto q = f.cell[letters::slot(c)][0]; int a = f.ch, b = -1; for (int y = 0; y < f.ch; ++y) for (int x = 0; x < f.cw; ++x) if (f.alpha[size_t(q.y + y) * f.w + q.x + x] > 90) { a = std::min(a, y); b = std::max(b, y); } return std::pair{a, b}; };
  const auto e = extent(L'E'); for (wchar_t c : {L'L', L'N', L'S', L'O', L'R', L'T', L'H'}) { const auto q = extent(c); if (std::abs(q.first - e.first) > 1 || std::abs(q.second - e.second) > 1) { std::printf("FAIL height of %c: %d-%d, E %d-%d\n", char(c), q.first, q.second, e.first, e.second); ++bad; } }
 }
 std::printf("%d failures; letters\n", bad); return bad;
}

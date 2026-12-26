// Smooth letters: every glyph drawn once with its true outline (GDI+, no grid fitting) into one image, at four positions
// inside a pixel so the spacing stays even. Max's own viewport text fits each letter to the pixel grid on its own, which
// makes some shorter or thinner than others and changes the look with the size.
#pragma once
#include <windows.h>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>
namespace letters {
constexpr int kPhases = 4;
inline int slot(wchar_t c) { return c >= 32 && c < 127 ? c - 32 : c >= 160 && c < 256 ? c - 65 : -1; } // Latin
constexpr int kCount = 191;
struct Glyph { int x = 0, y = 0; };
struct Font {
 int em = 0, cw = 0, ch = 0, base = 0, w = 0, h = 0; // a cell's size and its baseline; the image's size (powers of 2)
 double advance[kCount]{};
 Glyph cell[kCount][kPhases];
 std::vector<uint8_t> alpha; // rows from the top
 bool ok() const { return !alpha.empty(); }
 static constexpr int kPad = 2;
 bool has(const std::wstring& t) const { for (wchar_t c : t) if (slot(c) < 0) return false; return true; }
 double width(const std::wstring& t) const { double x = 0; for (wchar_t c : t) if (int s = slot(c); s >= 0) x += advance[s]; return x; }
 // where each glyph goes for a text that starts at (x, baseline): f(image x, image y, screen x, screen y)
 template <class F> void place(const std::wstring& t, double x, double baseline, F f) const {
  const int top = int(std::lround(baseline)) - base;
  for (wchar_t c : t) {
   const int s = slot(c); if (s < 0) continue;
   const int q = int(std::floor(x * kPhases + 0.5)), px = int(std::floor(double(q) / kPhases)), phase = q - px * kPhases;
   if (c != L' ' && c != 160) f(cell[s][phase].x, cell[s][phase].y, px - kPad, top);
   x += advance[s];
  }
 }
};
Font make(int em);
// 32-bit bottom-up image: one colour everywhere, the letters in the alpha.
inline std::vector<uint8_t> dib(const Font& f, double r, double g, double b) {
 std::vector<uint8_t> out(sizeof(BITMAPINFOHEADER) + size_t(f.w) * f.h * 4);
 auto* h = reinterpret_cast<BITMAPINFOHEADER*>(out.data()); h->biSize = sizeof(*h); h->biWidth = f.w; h->biHeight = f.h; h->biPlanes = 1; h->biBitCount = 32; h->biCompression = BI_RGB; h->biSizeImage = DWORD(f.w * f.h * 4);
 uint8_t* p = out.data() + sizeof(*h);
 const uint8_t c[3] = {uint8_t(std::lround(b * 255)), uint8_t(std::lround(g * 255)), uint8_t(std::lround(r * 255))};
 for (int y = f.h - 1; y >= 0; --y) for (int x = 0; x < f.w; ++x, p += 4) { p[0] = c[0]; p[1] = c[1]; p[2] = c[2]; p[3] = f.alpha[size_t(y) * f.w + x]; }
 return out;
}
}

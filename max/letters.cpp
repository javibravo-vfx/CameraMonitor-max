// On its own because GDI+ and the 3ds Max SDK both have a Color, a Bitmap and a Rect.
#include "letters.hpp"
#include <objidl.h>
#define GDIPVER 0x0110
namespace Gdiplus { using std::min; using std::max; }
#include <gdiplus.h>
namespace letters {
Font make(int em) {
 using namespace Gdiplus;
 Font f; f.em = em;
 GdiplusStartupInput in; ULONG_PTR token = 0; if (GdiplusStartup(&token, &in, nullptr) != Ok) return f;
 {
  INT style = FontStyleRegular;
  FontFamily semi(L"Segoe UI Semibold"), regular(L"Segoe UI"), other(L"Tahoma");
  const FontFamily* fam = semi.IsAvailable() ? &semi : regular.IsAvailable() ? &regular : &other;
  const double up = double(fam->GetCellAscent(style)) / fam->GetEmHeight(style), down = double(fam->GetCellDescent(style)) / fam->GetEmHeight(style);
  // advances from a big, unfitted size
  WCHAR name[LF_FACESIZE]{}; fam->GetFamilyName(name);
  HDC dc = CreateCompatibleDC(nullptr); HFONT big = CreateFontW(-2048, 0, 0, 0, fam == &semi ? 600 : 400, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_PRECIS, 0, ANTIALIASED_QUALITY, 0, name);
  HGDIOBJ old = SelectObject(dc, big); double widest = 0;
  for (int s = 0; s < kCount; ++s) { const wchar_t c = wchar_t(s < 95 ? s + 32 : s + 65); SIZE e{}; GetTextExtentPoint32W(dc, &c, 1, &e); f.advance[s] = e.cx * double(em) / 2048; widest = std::max(widest, f.advance[s]); }
  SelectObject(dc, old); DeleteObject(big); DeleteDC(dc);
  f.base = int(std::ceil(up * em)) + Font::kPad; f.cw = int(std::ceil(widest)) + 2 * Font::kPad + 2; f.ch = f.base + int(std::ceil(down * em)) + Font::kPad;
  f.w = 512; f.h = 256;
  while ((f.w / f.cw) * (f.h / f.ch) < kCount * kPhases) { if (f.w <= f.h) f.w *= 2; else f.h *= 2; }
  Bitmap image(f.w, f.h, PixelFormat32bppARGB); Graphics g(&image); g.Clear(Color(255, 0, 0, 0));
  g.SetSmoothingMode(SmoothingModeAntiAlias8x8); g.SetPixelOffsetMode(PixelOffsetModeHalf); SolidBrush white(Color(255, 255, 255, 255));
  const int columns = f.w / f.cw; int n = 0;
  for (int s = 0; s < kCount; ++s) for (int p = 0; p < kPhases; ++p, ++n) {
   f.cell[s][p] = {n % columns * f.cw, n / columns * f.ch};
   const wchar_t c = wchar_t(s < 95 ? s + 32 : s + 65); if (c == L' ' || c == 160) continue;
   GraphicsPath path; const PointF at(REAL(f.cell[s][p].x + Font::kPad + double(p) / kPhases), REAL(f.cell[s][p].y + f.base - up * em));
   path.AddString(&c, 1, fam, style, REAL(em), at, StringFormat::GenericTypographic()); g.FillPath(&white, &path);
  }
  g.Flush(FlushIntentionSync);
  BitmapData d; Rect all(0, 0, f.w, f.h);
  if (image.LockBits(&all, ImageLockModeRead, PixelFormat32bppARGB, &d) == Ok) {
   f.alpha.resize(size_t(f.w) * f.h);
   for (int y = 0; y < f.h; ++y) { auto* row = static_cast<const uint8_t*>(d.Scan0) + ptrdiff_t(y) * d.Stride; for (int x = 0; x < f.w; ++x) f.alpha[size_t(y) * f.w + x] = row[x * 4 + 1]; }
   image.UnlockBits(&d);
  }
 }
 GdiplusShutdown(token); return f;
}
}

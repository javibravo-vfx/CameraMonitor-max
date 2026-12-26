// Camera Monitor - camera modifier for 3ds Max 2025, 2026 and 2027.
// It draws inside the viewport's own redraw (ViewportDisplayCallback, like Overscan Modifier): no window, no timer, no
// copy of the screen. When the viewport doesn't redraw, it costs nothing. The camera itself is passed through untouched.
#include <max.h>
#include <iparamb2.h>
#include <iparamm2.h>
#include <gencam.h>
#include <modstack.h>
#include <units.h>
#include <winutil.h>
#include <custcont.h>
#include <shellapi.h>
#include <maxapi.h>
#include <Scene/IPhysicalCamera.h>
#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <map>
#include <string>
#include <utility>
#include <vector>
#include <Graphics/ViewSystem/IRenderView2.h>
#include "monitor.hpp"
#include "resource.h"
namespace {
HINSTANCE instance{};
const Class_ID kMonitorClass(0x3d1c5e27, 0x52a94f0b);
constexpr wchar_t kName[] = L"Camera Monitor";
enum : ParamID { pFrame, pCamera, pAngles, pHeight, pSpeed, pTime, pScene, pLevel, pThirds, pCross, pImperial, pFraming, pObject, pFront, pGround, pOpacity, pSensor, pSize, pAutoSF };
double cost(); // milliseconds the last redraws spent in the monitor, 0 when none did
void refresh(); // tells the viewports that what is drawn over them has changed
void redraw() { refresh(); if (auto* i = GetCOREInterface()) i->RedrawViews(i->GetTime()); }
CameraObject* baseCamera(INode* n) {
 if (!n || !n->GetObjectRef()) return nullptr;
 auto* b = n->GetObjectRef()->FindBaseObject();
 return b && b->SuperClassID() == CAMERA_CLASS_ID ? static_cast<CameraObject*>(b) : nullptr;
}
class MonitorDesc final : public ClassDesc2 {
public:
 int IsPublic() override { return TRUE; }
 void* Create(BOOL) override;
 const MCHAR* ClassName() override { return kName; }
 const MCHAR* NonLocalizedClassName() override { return kName; }
 SClass_ID SuperClassID() override { return OSM_CLASS_ID; }
 Class_ID ClassID() override { return kMonitorClass; }
 const MCHAR* Category() override { return L"VFX"; }
 const MCHAR* InternalName() override { return L"CameraMonitor"; }
 HINSTANCE HInstance() override { return instance; }
} desc;
class PanelProc final : public ParamMap2UserDlgProc {
public:
 INT_PTR DlgProc(TimeValue, IParamMap2* map, HWND, UINT msg, WPARAM wp, LPARAM) override {
  if (msg == WM_COMMAND && LOWORD(wp) == IDC_CLEAR && map && map->GetParamBlock()) {
   map->GetParamBlock()->SetValue(pObject, 0, static_cast<INode*>(nullptr)); redraw(); return TRUE;
  }
  return FALSE;
 }
 void DeleteThis() override {}
} panelProc;
#define FLAG(id, name, def, ctl) id, name, TYPE_BOOL, 0, 0, p_default, def, p_ui, TYPE_SINGLECHEKBOX, ctl, p_end
ParamBlockDesc2 block(0, L"monitor", IDS_TITLE, &desc, P_AUTO_CONSTRUCT | P_AUTO_UI, 0,
 IDD_MONITOR, IDS_TITLE, 0, 0, &panelProc,
 FLAG(pFrame, L"showFrame", TRUE, IDC_FRAME),
 FLAG(pCamera, L"showLens", TRUE, IDC_CAMERA),
 FLAG(pAngles, L"showAngles", TRUE, IDC_ANGLES),
 FLAG(pHeight, L"showHeight", TRUE, IDC_HEIGHT),
 FLAG(pSpeed, L"showSpeed", TRUE, IDC_SPEED),
 FLAG(pTime, L"showTime", TRUE, IDC_TIME),
 FLAG(pScene, L"showScene", TRUE, IDC_SCENE),
 FLAG(pLevel, L"rollScale", FALSE, IDC_LEVEL),
 FLAG(pThirds, L"thirds", FALSE, IDC_THIRDS),
 FLAG(pCross, L"cross", FALSE, IDC_CENTER),
 FLAG(pImperial, L"imperial", FALSE, IDC_IMPERIAL),
 pFraming, L"framing", TYPE_FLOAT, 0, 0, p_default, 0.0f, p_range, 0.0f, 10.0f,
  p_ui, TYPE_SPINNER, EDITTYPE_FLOAT, IDC_FRAMING, IDC_FRAMING_SPIN, 0.01f, p_end,
 pObject, L"speedObject", TYPE_INODE, 0, 0, p_ui, TYPE_PICKNODEBUTTON, IDC_OBJECT, p_end,
 pFront, L"frontAxis", TYPE_INT, 0, 0, p_default, 3,
  p_ui, TYPE_INT_COMBOBOX, IDC_FRONT, 0, p_end,
 pGround, L"groundZ", TYPE_WORLD, 0, 0, p_default, 0.0f, p_range, -1e9f, 1e9f,
  p_ui, TYPE_SPINNER, EDITTYPE_UNIVERSE, IDC_GROUND, IDC_GROUND_SPIN, SPIN_AUTOSCALE, p_end,
 FLAG(pSensor, L"showSensor", TRUE, IDC_SENSOR),
 pSize, L"textSize", TYPE_INT, 0, 0, p_default, 0,
  p_ui, TYPE_INT_COMBOBOX, IDC_SIZE, 0, p_end,
 FLAG(pAutoSF, L"autoSafeFrame", TRUE, IDC_AUTO_SF),
 pOpacity, L"boxOpacity", TYPE_INT, 0, 0, p_default, 60, p_range, 0, 100,
  p_ui, TYPE_SPINNER, EDITTYPE_INT, IDC_OPACITY, IDC_OPACITY_SPIN, 1.0f, p_end,
 p_end);
#undef FLAG

INT_PTR CALLBACK aboutProc(HWND h, UINT msg, WPARAM wp, LPARAM) {
 if (msg == WM_INITDIALOG) { SetDlgItemTextW(h, IDC_VERSION, L"Camera Monitor " MONITOR_VERSION L" Alpha"); SetTimer(h, 1, 500, nullptr); return TRUE; }
 if (msg == WM_DESTROY) { KillTimer(h, 1); return FALSE; }
 if (msg == WM_TIMER) { // how much each redraw costs on this computer
  if (!IsWindowVisible(h)) return TRUE;
  wchar_t text[64], old[64]{}; const double ms = cost();
  if (ms > 0) swprintf_s(text, L"Cost per redraw: %.2f ms", ms); else wcscpy_s(text, L"Cost per redraw: -");
  GetDlgItemTextW(h, IDC_COST, old, 64); if (wcscmp(text, old)) SetDlgItemTextW(h, IDC_COST, text);
  return TRUE;
 }
 if (msg == WM_COMMAND && (LOWORD(wp) == IDC_GITHUB || LOWORD(wp) == IDC_UPDATES)) {
  ShellExecuteW(h, L"open", LOWORD(wp) == IDC_GITHUB ? L"https://github.com/javibravo-vfx/CameraMonitor-max" : L"https://github.com/javibravo-vfx/CameraMonitor-max/releases/latest", nullptr, nullptr, SW_SHOWNORMAL);
  return TRUE;
 }
 return FALSE;
}
void combo(HWND dialog, int id, std::initializer_list<const wchar_t*> texts, int current) {
 HWND c = GetDlgItem(dialog, id); SendMessageW(c, CB_RESETCONTENT, 0, 0);
 for (auto* t : texts) SendMessageW(c, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(t));
 SendMessageW(c, CB_SETCURSEL, current, 0);
}
class MonitorMod final : public Modifier {
 HWND about = nullptr;
public:
 IParamBlock2* pb = nullptr;
 // The movement of the followed object, kept until the time or the object changes: a rig is evaluated as little as possible.
 struct Motion { bool valid = false, exact = false; ULONG node = 0; TimeValue t = 0; Point3 now, a, b; double seconds = 0; } motion;
 // Where the camera keeps a parameter, so that its name is looked up once and not in every redraw.
 struct Slot { CameraObject* camera = nullptr; Class_ID cls; int block = -1; ParamID id = 0; } lensSlot, sensorSlot;
 explicit MonitorMod(bool loading) { if (!loading) desc.MakeAutoParamBlocks(this); }
 ~MonitorMod() override { DeleteAllRefsFromMe(); }
 void DeleteThis() override { delete this; }
 Class_ID ClassID() override { return kMonitorClass; }
 void GetClassName(MSTR& s, bool) const override { s = kName; }
 const MCHAR* GetObjectName(bool) const override { return kName; }
 // Pass-through: nothing about the camera changes (same route as Overscan Modifier).
 ChannelMask ChannelsUsed() override { return static_cast<ChannelMask>(0); }
 ChannelMask ChannelsChanged() override { return static_cast<ChannelMask>(0); }
 Class_ID InputType() override { return defObjectClassID; }
 bool AnyObjectFilter(Object* o) const override { auto* b = o ? o->FindBaseObject() : nullptr; return b && b->SuperClassID() == CAMERA_CLASS_ID; }
 void ModifyObject(TimeValue, ModContext&, ObjectState*, INode*) override {}
 Interval LocalValidity(TimeValue) override { return FOREVER; }
 CreateMouseCallBack* GetCreateMouseCallBack() override { return nullptr; }
 int NumParamBlocks() override { return 1; }
 IParamBlock2* GetParamBlock(int) override { return pb; }
 IParamBlock2* GetParamBlockByID(BlockID id) override { return pb && pb->ID() == id ? pb : nullptr; }
 int NumRefs() override { return 1; }
 RefTargetHandle GetReference(int i) override { return i == 0 ? pb : nullptr; }
 void SetReference(int i, RefTargetHandle r) override { if (i == 0) pb = static_cast<IParamBlock2*>(r); }
 int NumSubs() override { return 1; }
 Animatable* SubAnim(int i) override { return i == 0 ? pb : nullptr; }
 MSTR SubAnimName(int, bool) override { return L"Parameters"; }
 // The options and the object it follows never concern the camera: the message stops here, so a moving car doesn't make
 // the camera evaluate again.
 RefResult NotifyRefChanged(const Interval&, RefTargetHandle target, PartID&, RefMessage message, BOOL) override {
  if (message == REFMSG_CHANGE && target == pb) {
   motion.exact = false; refresh();
   if (pb->GetMap() && pb->LastNotifyParamID() != pObject) block.InvalidateUI(pb->LastNotifyParamID());
   return REF_STOP;
  }
  return REF_SUCCEED;
 }
 RefTargetHandle Clone(RemapDir& remap) override { auto* m = new MonitorMod(true); m->ReplaceReference(0, remap.CloneRef(pb)); BaseClone(this, m, remap); return m; }
 void BeginEditParams(IObjParam* ip, ULONG flags, Animatable* prev) override {
  desc.BeginEditParams(ip, this, flags, prev);
  if (auto* map = pb ? pb->GetMap() : nullptr) { // the lists; the block writes the chosen one
   combo(map->GetHWnd(), IDC_FRONT, {L"+X", L"-X", L"+Y", L"-Y", L"+Z", L"-Z"}, pb->GetInt(pFront));
   combo(map->GetHWnd(), IDC_SIZE, {L"Small", L"Extra small"}, std::clamp(pb->GetInt(pSize), 0, 1));
  }
  about = ip->AddRollupPage(instance, MAKEINTRESOURCEW(IDD_ABOUT), aboutProc, L"About", 0, APPENDROLL_CLOSED);
  // Max opens a rollout as it was left the last time, whatever the flag says: closed, always.
  if (auto* rollups = GetCOREInterface()->GetCommandPanelRollup()) if (const int i = rollups->GetPanelIndex(about); i >= 0) rollups->SetPanelOpen(i, FALSE);
 }
 void EndEditParams(IObjParam* ip, ULONG flags, Animatable* next) override {
  if (about) { ip->DeleteRollupPage(about); about = nullptr; }
  desc.EndEditParams(ip, this, flags, next);
 }
};
void* MonitorDesc::Create(BOOL loading) { return new MonitorMod(loading != FALSE); }

MonitorMod* findMonitor(INode* node) {
 for (Object* o = node ? node->GetObjectRef() : nullptr; o && o->SuperClassID() == GEN_DERIVOB_CLASS_ID;) {
  auto* d = static_cast<IDerivedObject*>(o);
  for (int i = 0; i < d->NumModifiers(); ++i) if (auto* m = d->GetModifier(i); m && m->ClassID() == kMonitorClass) return static_cast<MonitorMod*>(m);
  o = d->GetObjRef();
 }
 return nullptr;
}
monitor::Vec vec(const Point3& p) { return {p.x, p.y, p.z}; }

// A camera's own parameter, in the millimetres it is written in; 0 when it has none.
double ownMM(MonitorMod::Slot& slot, CameraObject* c, TimeValue t, std::initializer_list<const wchar_t*> names) {
 if (slot.camera != c || slot.cls != c->ClassID()) {
  slot = {}; slot.camera = c; slot.cls = c->ClassID();
  for (auto* wanted : names) for (int i = 0; i < c->NumParamBlocks() && slot.block < 0; ++i) {
   auto* b = c->GetParamBlock(i); if (!b) continue;
   for (int j = 0; j < b->NumParams() && slot.block < 0; ++j) {
    const ParamID id = b->IndextoID(j); auto& def = b->GetParamDef(id);
    if (def.int_name && !_wcsicmp(def.int_name, wanted) && (def.type == TYPE_FLOAT || def.type == TYPE_WORLD)) { slot.block = i; slot.id = id; }
   }
  }
 }
 if (slot.block < 0 || slot.block >= c->NumParamBlocks()) return 0;
 auto* b = c->GetParamBlock(slot.block); if (!b) return 0;
 Interval v = FOREVER; const float mm = b->GetFloat(slot.id, t, v); return mm > 0 ? mm : 0;
}
// Width of the sensor: the camera's own (Physical, V-Ray, Corona), or Render Setup's aperture for a standard camera.
double sensorMM(MonitorMod* m, CameraObject* c, TimeValue t, Interface* ip) {
 if (auto* ph = dynamic_cast<MaxSDK::IPhysicalCamera*>(c)) { Interval v = FOREVER; const double mm = ph->GetFilmWidth(t, v) * GetSystemUnitScale(UNITS_MILLIMETERS); if (mm > 0) return mm; }
 const double own = ownMM(m->sensorSlot, c, t, {L"film_width", L"film_width_mm", L"filmWidth", L"sensor_width"});
 return own > 0 ? own : ip->GetRendApertureWidth();
}
// Lens as set in the camera, without zoom, breathing or overscan.
double lensMM(MonitorMod* m, CameraObject* c, TimeValue t, double sensor) {
 if (const double own = ownMM(m->lensSlot, c, t, {L"focal_length_mm", L"focal_length"}); own > 0) return own;
 const double f = c->GetFOV(t); return f > 0 ? sensor / (2 * std::tan(f / 2)) : 0;
}
bool shows(MonitorMod* m) { return m && m->pb && m->IsEnabled() && m->IsEnabledInViews(); }
double renderAspect(Interface* ip) { return ip->GetRendHeight() > 0 ? double(ip->GetRendWidth()) * ip->GetRendPixelAspect() / ip->GetRendHeight() : 0; }
SIZE viewSize(ViewExp* v) { // what is really being drawn: a preview has a size of its own, not the window's
 if (auto* v18 = dynamic_cast<ViewExp18*>(v)) if (auto* r = v18->GetRenderView()) if (r->GetViewWidth() > 0 && r->GetViewHeight() > 0) return {LONG(r->GetViewWidth()), LONG(r->GetViewHeight())};
 RECT q{}; GetClientRect(v->GetHWnd(), &q); return {q.right, q.bottom};
}
// Max's Safe Frame draws the scene in a region of its own that nothing can be painted around, so the box would stop at it.
// The picture is the same without it when the viewport isn't wider than the frame; when it is, only the Safe Frame shows
// the whole frame. Auto Safe Frame turns it off or on for that. Never from inside a redraw: a moment later, by a timer.
bool wantsSafeFrame(SIZE s, double aspect) { return s.cx > s.cy * aspect * 1.002; }
UINT_PTR sfTimer = 0; DWORD sfLast = 0;
void CALLBACK setSafeFrames(HWND, UINT, UINT_PTR id, DWORD) {
 KillTimer(nullptr, id); sfTimer = 0;
 auto* ip = GetCOREInterface7(); if (!ip) return;
 bool changed = false; const double aspect = renderAspect(ip);
 for (int i = 0; i < ip->getNumViewports(); ++i) {
  ViewExp& v = ip->getViewExp(i);
  if (!v.IsAlive() || !v.IsEnabled() || v.GetViewType() != VIEW_CAMERA) continue;
  auto* m = findMonitor(v.GetViewCamera());
  if (!shows(m) || !m->pb->GetInt(pAutoSF) || !m->pb->GetInt(pFrame)) continue;
  const SIZE s = viewSize(&v); if (s.cx < 160 || s.cy < 90) continue;
  const bool want = wantsSafeFrame(s, aspect);
  if ((v.getSFDisplay() != 0) != want) { v.setSFDisplay(want); changed = true; }
 }
 if (changed) { refresh(); ip->ForceCompleteRedraw(FALSE); }
}
class Drawer final : public ViewportDisplayCallback {
 std::map<std::pair<std::wstring, int>, int> widths; // text sizes: labels don't change, so measure them once
 // Line by line along the longer side, like the SDK's own gw.wRect: for the small marks.
 static void fill(GraphicsWindow* gw, const monitor::Item& i) {
  const int x0 = int(std::lround(i.x0)), y0 = int(std::lround(i.y0)), x1 = int(std::lround(i.x1)), y1 = int(std::lround(i.y1));
  const Color c = color(i.ink); gw->setColor(LINE_COLOR, c.r, c.g, c.b);
  IPoint3 p[2];
  if (x1 - x0 >= y1 - y0) for (int y = y0; y < y1; ++y) { p[0] = IPoint3(x0, y, 0); p[1] = IPoint3(x1, y, 0); gw->wPolyline(2, p, nullptr, FALSE, nullptr); }
  else for (int x = x0; x < x1; ++x) { p[0] = IPoint3(x, y0, 0); p[1] = IPoint3(x, y1, 0); gw->wPolyline(2, p, nullptr, FALSE, nullptr); }
 }
 // Black rectangles, see-through under 1: the way of the SDK's TestGraphicsWindow sample. Nitrous only takes triangles here.
 // Every colour of the material is 0, so it stays black with or without the viewport's lights.
 static void shade(GraphicsWindow* gw, const std::vector<monitor::Item>& items, monitor::Ink ink, float opacity) {
  if (opacity <= 0) return;
  Material m; m.Ka = m.Kd = m.Ks = Point3(0, 0, 0); m.shininess = m.shinStrength = 0; m.opacity = opacity;
  gw->setMaterial(m);
  if (opacity < 1) gw->setTransparency(GW_TRANSPARENCY | GW_TRANSPARENT_PASS);
  Point3 rgb[3] = {Point3(0, 0, 0), Point3(0, 0, 0), Point3(0, 0, 0)}, uvw[3] = {Point3(0, 0, 0), Point3(0, 0, 0), Point3(0, 0, 0)};
  gw->setColor(FILL_COLOR, 0.f, 0.f, 0.f);
  for (auto& i : items) if (i.kind == monitor::Item::Fill && i.ink == ink) {
   const int x0 = int(std::lround(i.x0)), y0 = int(std::lround(i.y0)), x1 = int(std::lround(i.x1)), y1 = int(std::lround(i.y1));
   IPoint3 a[3] = {IPoint3(x0, y1, 0), IPoint3(x1, y1, 0), IPoint3(x1, y0, 0)}, b[3] = {IPoint3(x0, y1, 0), IPoint3(x1, y0, 0), IPoint3(x0, y0, 0)};
   gw->wPolygon(3, a, rgb, uvw); gw->wPolygon(3, b, rgb, uvw);
  }
  if (opacity < 1) gw->setTransparency(0);
  m.opacity = 1; gw->setMaterial(m);
 }
double dpi = 96, dpiFor = 0;
public:
 double ms = 0; // what the last redraws cost
 static Color color(monitor::Ink k) {
  switch (k) {
   case monitor::Ink::Box: case monitor::Ink::Black: return Color(0.f, 0.f, 0.f);
   case monitor::Ink::Dim: return Color(0.74f, 0.76f, 0.78f); case monitor::Ink::Green: return Color(0.31f, 0.77f, 0.42f);
   case monitor::Ink::Amber: return Color(0.94f, 0.73f, 0.29f); case monitor::Ink::Soft: return Color(0.6f, 0.6f, 0.6f);
   default: return Color(0.957f, 0.957f, 0.957f);
  }
 }
 BOOL Foreground() override { return TRUE; }
 void GetViewportRect(TimeValue, ViewExp* v, Rect* r) override { RECT q{}; GetClientRect(v->GetHWnd(), &q); *r = q; }
 void read(monitor::Data& d, TimeValue t, INode* n, CameraObject* cam, MonitorMod* m, Interface* ip) {
  const double unit = GetSystemUnitScale(UNITS_METERS); auto* pb = m->pb;
  const Matrix3 tm = n->GetNodeTM(t); const Point3 at = tm.GetRow(3);
  d.a = monitor::angles(vec(Normalize(tm.GetRow(0))), vec(Normalize(tm.GetRow(1))), vec(Normalize(tm.GetRow(2))));
  d.camera = n->GetName(); d.height = (at.z - pb->GetFloat(pGround, t)) * unit;
  std::wstring file = ip->GetCurFileName().data(); if (auto dot = file.rfind(L'.'); dot != std::wstring::npos) file.resize(dot);
  d.scene = file; d.frame = t / GetTicksPerFrame(); d.fps = GetFrameRate();
  d.sensor = sensorMM(m, cam, t, ip); d.lens = lensMM(m, cam, t, d.sensor);
  if (auto* ph = dynamic_cast<MaxSDK::IPhysicalCamera*>(cam)) { Interval v = FOREVER; d.focus = ph->GetFocusDistance(t, v) * unit; d.hasFocus = d.focus > 0; }
  INode* o = pb->GetINode(pObject, t);
  if (!o || !pb->GetInt(pSpeed, t)) return;
  const Matrix3 om = o->GetNodeTM(t); const Point3 now = om.GetRow(3); const ULONG id = o->GetHandle(); const int f = GetTicksPerFrame();
  auto& mo = m->motion; const bool known = mo.valid && mo.node == id;
  const TimeValue gone = known ? t - mo.t : 0;
  if (known && !gone && mo.exact) {} // the same moment again: another viewport, an orbit, a progressive redraw
  else if (known && gone && std::abs(gone) <= 5 * f && (ip->IsAnimPlaying() || (GetAsyncKeyState(VK_LBUTTON) & 0x8000)))
   // playing, or dragging the time slider: the previous redraw already has a position close by
   mo = {true, true, id, t, now, gone > 0 ? mo.now : now, gone > 0 ? now : mo.now, TicksToSec(std::abs(gone))};
  else if (known && !gone && (GetAsyncKeyState(VK_LBUTTON) & 0x8000)) mo.now = now; // it is being moved by hand: measured when it is let go
  else mo = {true, true, id, t, now, o->GetNodeTM(t - f).GetRow(3), o->GetNodeTM(t + f).GetRow(3), TicksToSec(2 * f)};
  const Point3 a = mo.a, b = mo.b; const double seconds = mo.seconds;
  const int k = std::clamp(pb->GetInt(pFront, t), 0, 5); Point3 nose = om.GetRow(k / 2); if (k % 2) nose = -nose;
  d.hasObject = true; d.distance = Length(now - at) * unit; d.speed = monitor::kmh(vec(a), vec(b), seconds, unit);
  d.hasDrift = monitor::drift(vec(a), vec(b), vec(nose), d.speed, d.drift);
 }
 void Display(TimeValue t, ViewExp* v, int) override {
  if (!v || v->GetViewType() != VIEW_CAMERA) return;
  INode* n = v->GetViewCamera(); MonitorMod* m = findMonitor(n);
  if (!shows(m)) return;
  auto* ip = GetCOREInterface(); auto* cam = baseCamera(n); auto* gw = v->getGW();
  if (!ip || !cam || !gw || renderAspect(ip) <= 0) return;
  const SIZE q = viewSize(v);
  LARGE_INTEGER start{}, stop{}, rate{}; QueryPerformanceCounter(&start);
  try {
   monitor::Data d; d.aspect = renderAspect(ip);
   read(d, t, n, cam, m, ip);
   auto on = [&](ParamID id) { return m->pb->GetInt(id, t) != 0; };
   monitor::Options o; o.box = on(pFrame); o.camera = on(pCamera); o.angles = on(pAngles); o.height = on(pHeight); o.speed = on(pSpeed);
   o.time = on(pTime); o.scene = on(pScene); o.level = on(pLevel); o.thirds = on(pThirds); o.cross = on(pCross); o.imperial = on(pImperial);
   o.framing = m->pb->GetFloat(pFraming, t); o.sensor = on(pSensor); o.safeFrame = v->getSFDisplay() != 0;
   if (o.box && on(pAutoSF) && o.safeFrame != wantsSafeFrame(q, d.aspect) && !sfTimer && GetTickCount() - sfLast > 1000) { sfLast = GetTickCount(); sfTimer = SetTimer(nullptr, 0, 20, setSafeFrames); }
   // Max's menu ([+] [camera] [Standard] [Default Shading]): it has no size to ask for, so this is measured on screen
   const double ui = MaxSDK::UIScaled(100) / 100.0;
   o.menuW = (225 + 7.2 * d.camera.size()) * ui; o.menuH = 28 * ui;
   constexpr double sizes[] = {0.0105, 0.0085};
   o.text = sizes[std::clamp(m->pb->GetInt(pSize, t), 0, 1)];
   const DWORD limits = gw->getRndLimits(); const auto size = gw->GetTextPointSize(); const auto weight = gw->GetTextWeight();
   gw->SetTextWeight(400);
   auto measure = [&](const std::wstring& s, int p) {
    if (widths.size() > 2000) widths.clear();
    auto [it, fresh] = widths.try_emplace(std::make_pair(s, p), 0);
    if (fresh) { gw->SetTextPointSize(p); SIZE e{}; gw->getTextExtents(s.c_str(), &e); it->second = int(e.cx); }
    return double(it->second);
   };
   // How many pixels Max gives a point here (it depends on its own scaling): asked to its text, not to Windows.
   if (ui != dpiFor) {
    gw->SetTextPointSize(20); SIZE em{}; gw->getTextExtents(L"Hg", &em);
    dpi = em.cy > 5 ? em.cy / 1.15 * 72 / 20 : 96; dpiFor = ui; widths.clear();
   }
   const auto items = monitor::layout(q.cx, q.cy, d, o, measure, dpi);
   gw->setRndLimits((limits | GW_COLOR_VERTS | GW_TRANSPARENCY | GW_TRANSPARENT_PASS) & ~(GW_Z_BUFFER | GW_WIREFRAME | GW_TEXTURE | GW_BACKCULL));
   shade(gw, items, monitor::Ink::Black, 1.0f);
   if (o.box) shade(gw, items, monitor::Ink::Box, m->pb->GetInt(pOpacity, t) / 100.0f);
   gw->setRndLimits(GW_WIREFRAME);
   for (auto& i : items) if (i.kind == monitor::Item::Fill && i.ink != monitor::Ink::Box && i.ink != monitor::Ink::Black) fill(gw, i);
   for (auto& i : items) if (i.kind == monitor::Item::Line) {
    const Color c = color(i.ink); gw->setColor(LINE_COLOR, c.r, c.g, c.b);
    IPoint3 p[2] = {IPoint3(int(std::lround(i.x0)), int(std::lround(i.y0)), 0), IPoint3(int(std::lround(i.x1)), int(std::lround(i.y1)), 0)}; gw->wPolyline(2, p, nullptr, FALSE, nullptr);
   }
   int set = 0;
   for (auto& i : items) if (i.kind == monitor::Item::Text) {
    const Color c = color(i.ink); gw->setColor(TEXT_COLOR, c.r, c.g, c.b);
    if (i.points != set) { gw->SetTextPointSize(i.points); set = i.points; }
    IPoint3 p(int(std::lround(i.x0)), int(std::lround(i.y0)), 0); gw->wText(&p, i.text.c_str());
   }
   gw->SetTextPointSize(size); gw->SetTextWeight(weight); gw->setRndLimits(limits);
   QueryPerformanceCounter(&stop); QueryPerformanceFrequency(&rate);
   const double now = 1000.0 * (stop.QuadPart - start.QuadPart) / rate.QuadPart; ms = ms > 0 ? ms * 0.9 + now * 0.1 : now;
  } catch (...) {}
 }
} drawer;
double cost() { return drawer.ms; }
void refresh() { if (auto* i = GetCOREInterface()) i->NotifyViewportDisplayCallbackChanged(FALSE, &drawer); }
// Some viewport is looking through a camera with a monitor.
bool onScreen() {
 auto* ip = GetCOREInterface7(); if (!ip) return false;
 for (int i = 0; i < ip->getNumViewports(); ++i) {
  ViewExp& v = ip->getViewExp(i);
  if (v.IsAlive() && v.IsEnabled() && v.GetViewType() == VIEW_CAMERA && shows(findMonitor(v.GetViewCamera()))) return true;
 }
 return false;
}
// The numbers change with every frame: say so before the viewport draws it. Without a monitor in sight, nothing is asked.
class Clock final : public TimeChangeCallback { public: void TimeChanged(TimeValue) override { if (onScreen()) refresh(); } } timeClock;
}
BOOL WINAPI DllMain(HINSTANCE h, DWORD reason, LPVOID) { if (reason == DLL_PROCESS_ATTACH) { instance = h; MaxSDK::Util::UseLanguagePackLocale(); DisableThreadLibraryCalls(h); } return TRUE; }
extern "C" {
__declspec(dllexport) const MCHAR* LibDescription() { return kName; }
__declspec(dllexport) int LibNumberClasses() { return 1; }
__declspec(dllexport) ClassDesc* LibClassDesc(int i) { return i == 0 ? &desc : nullptr; }
__declspec(dllexport) ULONG LibVersion() { return VERSION_3DSMAX; }
__declspec(dllexport) ULONG CanAutoDefer() { return 0; }
__declspec(dllexport) int LibInitialize() { GetCOREInterface()->RegisterViewportDisplayCallback(FALSE, &drawer); GetCOREInterface()->RegisterTimeChangeCallback(&timeClock); return TRUE; }
__declspec(dllexport) int LibShutdown() { if (sfTimer) KillTimer(nullptr, sfTimer); GetCOREInterface()->UnRegisterTimeChangeCallback(&timeClock); GetCOREInterface()->UnRegisterViewportDisplayCallback(FALSE, &drawer); return TRUE; }
}

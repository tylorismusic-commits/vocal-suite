// Vocal Suite — REAPER TCP/MCP embedded layout
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <initializer_list>
#include <vector>

#include "params.hpp"

namespace vocal {
namespace embed {

enum class Kind { Knob, Pill, Fader };
constexpr double kListThreshold = 140.0;

struct Cell {
  Kind kind = Kind::Knob;
  uint32_t param = 0;
  const char* label = "";
  double x = 0.0, y = 0.0, w = 0.0, h = 0.0;
};
struct Section {
  const char* title = "";
  double x = 0.0, y = 0.0, w = 0.0, h = 0.0;
};
struct Rect {
  double x = 0.0, y = 0.0, w = 0.0, h = 0.0;
};
struct Layout {
  double width = 0.0, height = 0.0;
  double pad = 0.0, headY = 0.0, headH = 0.0, innerX = 0.0, innerW = 0.0;
  double boxX = 0.0, boxW = 0.0, secHeadH = 0.0, pillH = 0.0, rowGap = 0.0;
  double boxPad = 0.0, knobH = 0.0, faderH = 0.0;
  bool listMode = false;
  Rect powerRect, busRect, meterRect;
  std::vector<Cell> cells;
  std::vector<Section> sections;
};

inline double clampd(double v, double lo, double hi) {
  return std::max(lo, std::min(v, hi));
}
inline bool hasBus() { return false; }

struct RowItem {
  Kind kind;
  uint32_t param;
  const char* label;
};

inline void fillHeader(Layout& L, double W, double H) {
  L.width = W;
  L.pad = clampd(W * 0.035, 3.0, 9.0);
  L.innerX = L.pad;
  L.innerW = std::max(10.0, W - 2.0 * L.pad - 9.0);
  L.headY = L.pad * 0.6;
  L.headH = clampd(H * 0.040, 22.0, 30.0);
  L.powerRect = {L.innerX, L.headY, L.headH, L.headH};
}

inline void addKnobRow(Layout& L, double cx, double cellW, double& ry,
                       double rowH, double rowGap,
                       std::initializer_list<RowItem> items) {
  int idx = 0;
  for (const RowItem& it : items) {
    const double cellX = cx + idx * cellW;
    if (it.kind == Kind::Pill) {
      const double ph = clampd(rowH * 0.42, 16.0, 24.0);
      const double pw = std::min(cellW * 0.88, 72.0);
      const double px = cellX + (cellW - pw) * 0.5;
      const double py = ry + (rowH - ph) * 0.5 - std::min(4.0, rowH * 0.08);
      L.cells.push_back({Kind::Pill, it.param, it.label, px, py, pw, ph});
    } else {
      L.cells.push_back({Kind::Knob, it.param, it.label, cellX, ry, cellW, rowH});
    }
    ++idx;
  }
  ry += rowH + rowGap;
}

inline void addStrip(Layout& L, double cx, double cw, double W, double& ry,
                     double pillH, double rowGap,
                     std::initializer_list<RowItem> items) {
  const int n = static_cast<int>(items.size());
  const double gap = clampd(W * 0.008, 1.0, 2.0);
  const double pw = (cw - gap * (n - 1)) / n;
  int idx = 0;
  for (const RowItem& it : items) {
    L.cells.push_back({Kind::Pill, it.param, it.label,
                       cx + idx * (pw + gap), ry, pw, pillH});
    ++idx;
  }
  ry += pillH + rowGap;
}

inline Layout buildGridLayout(double W, double viewH) {
  Layout L;
  fillHeader(L, W, viewH);
  L.listMode = false;
  const double naturalMin = clampd(W * 7.5, 1100.0, 1600.0);
  const double H = std::max(viewH, naturalMin);
  L.height = H;
  const double bodyTop = L.headY + L.headH + L.pad * 0.5;
  const double bodyH = std::max(20.0, H - L.pad - bodyTop);
  const double sectionGap = clampd(W * 0.02, 2.0, 4.0);
  L.secHeadH = clampd(W * 0.075, 11.0, 16.0);
  L.pillH = clampd(H * 0.016, 14.0, 20.0);
  L.rowGap = clampd(W * 0.012, 1.0, 2.5);
  L.boxPad = clampd(W * 0.02, 1.0, 3.0);
  L.boxX = L.innerX;
  L.boxW = L.innerW;

  // 21 knob rows, 10 strips, 1 fader, 10 sections, 22 gaps.
  constexpr int kKnobRows = 21;
  constexpr int kStrips = 10;
  constexpr int kSections = 10;
  constexpr int kRowGaps = 22;
  const double fixed = kStrips * L.pillH + kSections * L.secHeadH +
                       (kSections - 1) * sectionGap +
                       2 * kSections * L.boxPad + kRowGaps * L.rowGap;
  const double minFader = clampd(H * 0.06, 48.0, 120.0);
  double knobH = (bodyH - fixed - minFader) / kKnobRows;
  const double minKnob = std::max(12.0, L.pillH * 0.8);
  if (knobH < minKnob) knobH = minKnob;
  if (knobH > 60.0) knobH = 60.0;
  double faderH = bodyH - fixed - kKnobRows * knobH;
  if (faderH < 24.0) {
    const double available = bodyH - fixed;
    const double shrunk = (available - 24.0) / kKnobRows;
    if (shrunk < knobH) knobH = std::max(6.0, shrunk);
    faderH = bodyH - fixed - kKnobRows * knobH;
    if (faderH < 10.0) faderH = 10.0;
  }
  L.knobH = knobH;
  L.faderH = faderH;

  const double cx = L.boxX + L.boxPad;
  const double cw = L.boxW - 2.0 * L.boxPad;
  const double cellW = cw / 3.0;
  double y = bodyTop;
  auto section = [&](const char* title, double height) {
    Section s;
    s.title = title;
    s.x = L.boxX;
    s.y = y;
    s.w = L.boxW;
    s.h = height;
    L.sections.push_back(s);
    const double rowY = y + L.secHeadH + L.boxPad;
    y += height + sectionGap;
    return rowY;
  };
  auto knobs = [&](double& ry, std::initializer_list<RowItem> items) {
    addKnobRow(L, cx, cellW, ry, L.knobH, L.rowGap, items);
  };
  auto strip = [&](double& ry, std::initializer_list<RowItem> items) {
    addStrip(L, cx, cw, W, ry, L.pillH, L.rowGap, items);
  };
  auto secH = [&](int rows) {
    return L.secHeadH + 2 * L.boxPad + rows * L.knobH +
           (rows - 1) * L.rowGap;  // rows all knob rows
  };
  auto mixedH = [&](int knobRows, int stripsN) {
    return L.secHeadH + 2 * L.boxPad + knobRows * L.knobH +
           stripsN * L.pillH + (knobRows + stripsN - 1) * L.rowGap;
  };

  // INPUT
  {
    double ry = section("INPUT", mixedH(1, 1));
    knobs(ry, {{Kind::Knob, P_INPUT, "INPUT"},
               {Kind::Knob, P_HPF_FREQ, "HPF"}});
    strip(ry, {{Kind::Pill, P_POLARITY, "POLARITY"},
               {Kind::Pill, P_HPF_ON, "HPF ON"}});
  }
  // GATE
  {
    double ry = section("GATE", mixedH(2, 1));
    strip(ry, {{Kind::Pill, P_GATE_ON, "GATE"}});
    knobs(ry, {{Kind::Knob, P_GATE_THRESH, "THRESH"},
               {Kind::Knob, P_GATE_RANGE, "RANGE"},
               {Kind::Knob, P_GATE_ATTACK, "ATTACK"}});
    knobs(ry, {{Kind::Knob, P_GATE_RELEASE, "RELEASE"}});
  }
  // COMP
  {
    double ry = section("COMP", mixedH(2, 1));
    strip(ry, {{Kind::Pill, P_COMP_ON, "CMP"},
               {Kind::Pill, P_COMP_MODE, ""},
               {Kind::Pill, P_COMP_AUTO, "AUTO"}});
    knobs(ry, {{Kind::Knob, P_COMP_AMOUNT, "AMOUNT"},
               {Kind::Knob, P_COMP_SPEED, "SPEED"},
               {Kind::Knob, P_COMP_RATIO, "RATIO"}});
    knobs(ry, {{Kind::Knob, P_COMP_MIX, "MIX"}});
  }
  // TONE
  {
    double ry = section("TONE", mixedH(4, 1));
    strip(ry, {{Kind::Pill, P_TONE_ON, "TONE"}});
    knobs(ry, {{Kind::Knob, P_LOW_GAIN, "LOW"},
               {Kind::Knob, P_LOW_FREQ, "FREQ"},
               {Kind::Pill, P_LOW_BELL, ""}});
    knobs(ry, {{Kind::Knob, P_MID_GAIN, "MID"},
               {Kind::Knob, P_MID_FREQ, "FREQ"},
               {Kind::Knob, P_MID_Q, "Q"}});
    knobs(ry, {{Kind::Knob, P_HIGH_GAIN, "HIGH"},
               {Kind::Knob, P_HIGH_FREQ, "FREQ"},
               {Kind::Pill, P_HIGH_BELL, ""}});
    knobs(ry, {{Kind::Knob, P_AIR, "AIR"}});
  }
  // DRIVE
  {
    double ry = section("DRIVE", mixedH(1, 1));
    strip(ry, {{Kind::Pill, P_DRIVE_ON, "DRIVE"},
               {Kind::Pill, P_DRIVE_MODEL, ""}});
    knobs(ry, {{Kind::Knob, P_DRIVE_AMOUNT, "AMOUNT"},
               {Kind::Knob, P_DRIVE_CHAR, "CHAR"},
               {Kind::Knob, P_DRIVE_MIX, "MIX"}});
  }
  // DE-ESS
  {
    double ry = section("DE-ESS", mixedH(2, 1));
    strip(ry, {{Kind::Pill, P_DEESS_ON, "DE-ESS"}});
    knobs(ry, {{Kind::Knob, P_SIB_FREQ, "SIB"},
               {Kind::Knob, P_SIB_AMOUNT, "AMT"},
               {Kind::Knob, P_HARSH_FREQ, "HARSH"}});
    knobs(ry, {{Kind::Knob, P_HARSH_AMOUNT, "AMT"}});
  }
  // DOUBLE
  {
    double ry = section("DOUBLE", mixedH(2, 1));
    strip(ry, {{Kind::Pill, P_DOUBLE_ON, "DOUBLE"}});
    knobs(ry, {{Kind::Knob, P_DOUBLE_AMOUNT, "AMOUNT"},
               {Kind::Knob, P_DOUBLE_DELAY, "DELAY"},
               {Kind::Knob, P_DOUBLE_WIDTH, "WIDTH"}});
    knobs(ry, {{Kind::Knob, P_DOUBLE_MIX, "MIX"}});
  }
  // ECHO
  {
    double ry = section("ECHO", mixedH(3, 1));
    strip(ry, {{Kind::Pill, P_ECHO_ON, "ECHO"},
               {Kind::Pill, P_ECHO_SYNC, "SYNC"},
               {Kind::Pill, P_ECHO_DIV, ""},
               {Kind::Pill, P_ECHO_LOFI, "LO-FI"}});
    knobs(ry, {{Kind::Knob, P_ECHO_TIME, "TIME"},
               {Kind::Knob, P_ECHO_FEEDBACK, "FEEDBK"},
               {Kind::Knob, P_ECHO_TONE, "TONE"}});
    knobs(ry, {{Kind::Knob, P_ECHO_WIDTH, "WIDTH"},
               {Kind::Knob, P_ECHO_MOD, "MOD"},
               {Kind::Knob, P_ECHO_DUCK, "DUCK"}});
    knobs(ry, {{Kind::Knob, P_ECHO_MIX, "MIX"},
               {Kind::Knob, P_TEMPO, "TEMPO"}});
  }
  // SPACE
  {
    double ry = section("SPACE", mixedH(3, 1));
    strip(ry, {{Kind::Pill, P_SPACE_ON, "SPACE"},
               {Kind::Pill, P_SPACE_MODE, ""}});
    knobs(ry, {{Kind::Knob, P_SPACE_SIZE, "SIZE"},
               {Kind::Knob, P_SPACE_DECAY, "DECAY"},
               {Kind::Knob, P_SPACE_PREDELAY, "PRE"}});
    knobs(ry, {{Kind::Knob, P_SPACE_TONE, "TONE"},
               {Kind::Knob, P_SPACE_WIDTH, "WIDTH"},
               {Kind::Knob, P_SPACE_DUCK, "DUCK"}});
    knobs(ry, {{Kind::Knob, P_SPACE_MIX, "MIX"}});
  }
  // OUTPUT
  {
    const double h = L.secHeadH + 2 * L.boxPad + L.knobH + L.pillH +
                     L.faderH + 2 * L.rowGap;
    double ry = section("OUTPUT", h);
    strip(ry, {{Kind::Pill, P_LIMIT_ON, "LIMIT"}});
    knobs(ry, {{Kind::Knob, P_LIMIT_CEILING, "CEILING"}});
    const double faderW = cw * 0.50;
    L.cells.push_back(
        {Kind::Fader, P_OUTPUT, "OUTPUT", cx, ry, faderW, L.faderH});
    const double mg = clampd(W * 0.01, 1.0, 3.0);
    L.meterRect = {cx + faderW + mg, ry, cw - faderW - mg, L.faderH};
  }
  (void)secH;
  return L;
}

inline Layout buildListLayout(double W, double viewH) {
  Layout L;
  fillHeader(L, W, viewH);
  L.listMode = true;
  const double pad = L.pad;
  const double boxX = L.innerX;
  const double boxW = L.innerW;
  const double boxPad = clampd(W * 0.02, 1.0, 3.0);
  const double secHeadH = 12.0;
  const double rowGap = clampd(W * 0.015, 1.0, 2.0);
  const double sectionGap = clampd(W * 0.03, 2.0, 4.0);
  const double pillH = clampd(W * 0.24, 18.0, 24.0);
  const double baseRowH = clampd(W * 0.42, 28.0, 40.0);
  const double faderMin = clampd(W * 1.15, 72.0, 120.0);
  const double bodyTop = L.headY + L.headH + pad * 0.5;
  const double fixed = 10.0 * secHeadH + 20.0 * boxPad +
                       9.0 * sectionGap + 49.0 * rowGap;
  const double baseNatural = bodyTop + fixed + 45.0 * baseRowH +
                             13.0 * pillH + faderMin + pad;
  const double H = std::max(viewH, baseNatural);
  const double extra = H - baseNatural;
  double rowH = std::min(baseRowH + std::min(extra / 45.0,
                                             std::max(0.0, 46.0 - baseRowH)),
                         46.0);
  const double usedByRows = 45.0 * (rowH - baseRowH);
  const double faderH = faderMin + std::max(0.0, extra - usedByRows);
  L.height = H;
  L.boxX = boxX;
  L.boxW = boxW;
  L.secHeadH = secHeadH;
  L.pillH = pillH;
  L.rowGap = rowGap;
  L.boxPad = boxPad;
  L.knobH = rowH;
  L.faderH = faderH;

  const double cx = boxX + boxPad;
  const double cw = boxW - 2.0 * boxPad;
  double y = bodyTop;
  auto section = [&](const char* title, double height) {
    Section s;
    s.title = title;
    s.x = boxX;
    s.y = y;
    s.w = boxW;
    s.h = height;
    L.sections.push_back(s);
    const double rowY = y + secHeadH + boxPad;
    y += height + sectionGap;
    return rowY;
  };
  auto oneKnob = [&](double& ry, uint32_t param, const char* label) {
    addKnobRow(L, cx, cw, ry, rowH, rowGap, {{Kind::Knob, param, label}});
  };
  auto pills = [&](double& ry, std::initializer_list<RowItem> items) {
    addStrip(L, cx, cw, W, ry, pillH, rowGap, items);
  };
  auto hFor = [&](int knobRows, int stripsN, bool fader = false) {
    return secHeadH + 2 * boxPad + knobRows * rowH + stripsN * pillH +
           (fader ? faderH : 0.0) + (knobRows + stripsN + (fader ? 1 : 0) - 1) * rowGap;
  };

  // INPUT: 2 knobs + 1 strip
  {
    double ry = section("INPUT", hFor(2, 1));
    oneKnob(ry, P_INPUT, "INPUT");
    oneKnob(ry, P_HPF_FREQ, "HPF");
    pills(ry, {{Kind::Pill, P_POLARITY, "POLARITY"},
               {Kind::Pill, P_HPF_ON, "HPF ON"}});
  }
  // GATE: 4 knobs + 1 strip
  {
    double ry = section("GATE", hFor(4, 1));
    pills(ry, {{Kind::Pill, P_GATE_ON, "GATE"}});
    oneKnob(ry, P_GATE_THRESH, "THRESH");
    oneKnob(ry, P_GATE_RANGE, "RANGE");
    oneKnob(ry, P_GATE_ATTACK, "ATTACK");
    oneKnob(ry, P_GATE_RELEASE, "RELEASE");
  }
  // COMP: 4 knobs + 1 strip
  {
    double ry = section("COMP", hFor(4, 1));
    pills(ry, {{Kind::Pill, P_COMP_ON, "CMP"},
               {Kind::Pill, P_COMP_AUTO, "AUTO"},
               {Kind::Pill, P_COMP_MODE, ""}});
    oneKnob(ry, P_COMP_AMOUNT, "AMOUNT");
    oneKnob(ry, P_COMP_SPEED, "SPEED");
    oneKnob(ry, P_COMP_RATIO, "RATIO");
    oneKnob(ry, P_COMP_MIX, "MIX");
  }
  // TONE: 8 knobs + 3 strips
  {
    double ry = section("TONE", hFor(8, 3));
    pills(ry, {{Kind::Pill, P_TONE_ON, "TONE"}});
    oneKnob(ry, P_LOW_GAIN, "LOW");
    oneKnob(ry, P_LOW_FREQ, "LOW FREQ");
    pills(ry, {{Kind::Pill, P_LOW_BELL, ""}});
    oneKnob(ry, P_MID_GAIN, "MID");
    oneKnob(ry, P_MID_FREQ, "MID FREQ");
    oneKnob(ry, P_MID_Q, "MID Q");
    oneKnob(ry, P_HIGH_GAIN, "HIGH");
    oneKnob(ry, P_HIGH_FREQ, "HIGH FREQ");
    pills(ry, {{Kind::Pill, P_HIGH_BELL, ""}});
    oneKnob(ry, P_AIR, "AIR");
  }
  // DRIVE: 3 knobs + 1 strip
  {
    double ry = section("DRIVE", hFor(3, 1));
    pills(ry, {{Kind::Pill, P_DRIVE_ON, "DRIVE"},
               {Kind::Pill, P_DRIVE_MODEL, ""}});
    oneKnob(ry, P_DRIVE_AMOUNT, "AMOUNT");
    oneKnob(ry, P_DRIVE_CHAR, "CHAR");
    oneKnob(ry, P_DRIVE_MIX, "MIX");
  }
  // DE-ESS: 4 knobs + 1 strip
  {
    double ry = section("DE-ESS", hFor(4, 1));
    pills(ry, {{Kind::Pill, P_DEESS_ON, "DE-ESS"}});
    oneKnob(ry, P_SIB_FREQ, "SIB FREQ");
    oneKnob(ry, P_SIB_AMOUNT, "SIB AMT");
    oneKnob(ry, P_HARSH_FREQ, "HARSH Hz");
    oneKnob(ry, P_HARSH_AMOUNT, "HARSH");
  }
  // DOUBLE: 4 knobs + 1 strip
  {
    double ry = section("DOUBLE", hFor(4, 1));
    pills(ry, {{Kind::Pill, P_DOUBLE_ON, "DOUBLE"}});
    oneKnob(ry, P_DOUBLE_AMOUNT, "AMOUNT");
    oneKnob(ry, P_DOUBLE_DELAY, "DELAY");
    oneKnob(ry, P_DOUBLE_WIDTH, "WIDTH");
    oneKnob(ry, P_DOUBLE_MIX, "MIX");
  }
  // ECHO: 8 knobs + 2 strips
  {
    double ry = section("ECHO", hFor(8, 2));
    pills(ry, {{Kind::Pill, P_ECHO_ON, "ECHO"},
               {Kind::Pill, P_ECHO_SYNC, "SYNC"}});
    pills(ry, {{Kind::Pill, P_ECHO_DIV, ""},
               {Kind::Pill, P_ECHO_LOFI, "LO-FI"}});
    oneKnob(ry, P_ECHO_TIME, "TIME");
    oneKnob(ry, P_ECHO_FEEDBACK, "FEEDBACK");
    oneKnob(ry, P_ECHO_TONE, "TONE");
    oneKnob(ry, P_ECHO_WIDTH, "WIDTH");
    oneKnob(ry, P_ECHO_MOD, "MOD");
    oneKnob(ry, P_ECHO_DUCK, "DUCK");
    oneKnob(ry, P_ECHO_MIX, "MIX");
    oneKnob(ry, P_TEMPO, "TEMPO");
  }
  // SPACE: 7 knobs + 1 strip
  {
    double ry = section("SPACE", hFor(7, 1));
    pills(ry, {{Kind::Pill, P_SPACE_ON, "SPACE"},
               {Kind::Pill, P_SPACE_MODE, ""}});
    oneKnob(ry, P_SPACE_SIZE, "SIZE");
    oneKnob(ry, P_SPACE_DECAY, "DECAY");
    oneKnob(ry, P_SPACE_PREDELAY, "PRE-DELAY");
    oneKnob(ry, P_SPACE_TONE, "TONE");
    oneKnob(ry, P_SPACE_WIDTH, "WIDTH");
    oneKnob(ry, P_SPACE_DUCK, "DUCK");
    oneKnob(ry, P_SPACE_MIX, "MIX");
  }
  // OUTPUT: 1 knob + 1 strip + fader
  {
    double ry = section("OUTPUT", hFor(1, 1, true));
    pills(ry, {{Kind::Pill, P_LIMIT_ON, "LIMIT"}});
    oneKnob(ry, P_LIMIT_CEILING, "CEILING");
    const double faderW = cw * 0.55;
    L.cells.push_back(
        {Kind::Fader, P_OUTPUT, "OUTPUT", cx, ry, faderW, faderH});
    const double mg = clampd(W * 0.015, 1.0, 3.0);
    L.meterRect = {cx + faderW + mg, ry, cw - faderW - mg, faderH};
  }
  return L;
}

inline Layout buildLayout(double W, double viewH) {
  if (W < kListThreshold) return buildListLayout(W, viewH);
  return buildGridLayout(W, viewH);
}
inline bool scrollable(const Layout& L, double viewH) {
  return L.height > viewH + 0.5;
}

} // namespace embed
} // namespace vocal

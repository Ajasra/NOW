#include <math.h>
#include "faces.h"

// 200x200 Monochrome E-Ink Framebuffer Dimensions
#define EINK_WIDTH 200
#define EINK_HEIGHT 200

// =========================================================================
// BAYER 4x4 DITHER MATRIX FOR PHYSICAL HYSTERESIS SCARS
// =========================================================================
static const uint8_t BAYER4[4][4] = {
  { 0,  8,  2, 10},
  {12,  4, 14,  6},
  { 3, 11,  1,  9},
  {15,  7, 13,  5}
};

// Map coordinates for Spencer-Brown Mark across 4 chronometric quadrants:
// Q0 (Hours 12-2): Top-Left (┌)     - stem on left, canopy top right
// Q1 (Hours 3-5):  Top-Right (┐)    - stem on right, canopy top left
// Q2 (Hours 6-8):  Bottom-Right (┘) - stem on right, canopy bottom left
// Q3 (Hours 9-11): Bottom-Left (└)  - stem on left, canopy bottom right
static inline void mapQuadrantCoord(int x, int y, int quadrant, int &outX, int &outY) {
  if (quadrant == 1) {        // Hours 3-5: Top-Right (┐)
    outX = 199 - x;
    outY = y;
  } else if (quadrant == 2) { // Hours 6-8: Bottom-Right (┘)
    outX = 199 - x;
    outY = 199 - y;
  } else if (quadrant == 3) { // Hours 9-11: Bottom-Left (└)
    outX = x;
    outY = 199 - y;
  } else {                    // Hours 12-2: Top-Left (┌)
    outX = x;
    outY = y;
  }
}

// =========================================================================
// ORGANIC STOCHASTIC "CARBON DUST" NOISE HASH
// Produces non-repeating, blue-noise particulate distribution that mimics
// real electrophoretic soot / image retention on E-Paper glass.
// =========================================================================
static inline float getStochasticNoise(int x, int y) {
  uint32_t n = (uint32_t)x * 374761393UL + (uint32_t)y * 668265263UL;
  n = (n ^ (n >> 13)) * 1274126177UL;
  n = n ^ (n >> 16);
  return (float)(n & 0xFFFF) / 65535.0f;
}

template<typename DisplayType>
static inline void drawStochasticDustPixel(DisplayType& display, int x, int y, float density, uint16_t fgColor) {
  if (x < 0 || x >= EINK_WIDTH || y < 0 || y >= EINK_HEIGHT) return;
  if (density <= 0.0f) return;
  if (density >= 1.0f || getStochasticNoise(x, y) < density) {
    display.drawPixel(x, y, fgColor);
  }
}

// Low-level helper: safe pixel write with 4x4 Bayer dithering
template<typename DisplayType>
static inline void drawDitherPixel(DisplayType& display, int x, int y, float density, uint16_t fgColor, uint16_t bgColor) {
  drawStochasticDustPixel(display, x, y, density, fgColor);
}

// =========================================================================
// NOW: #06 — RE-ENTRY WATCH FACE ENGINE
// =========================================================================
template<typename DisplayType>
void drawReEntryFace(DisplayType& display, int hour, int minute, int day, int month, int year, bool isObservedWake) {
  // 1. Chronometric Quadrant & Sub-Hour
  int normHour = hour % 12; // 0..11
  int quadrant = normHour / 3; // 0: 12-2, 1: 3-5, 2: 6-8, 3: 9-11
  int subHour  = normHour % 3; // 0, 1, 2

  // 2. Daily Deterministic Seed (Spencer-Brown Arbitrary Distinction)
  int dayOfYear = day + month * 31;
  uint32_t seed = ((uint32_t)dayOfYear * 2654435761UL) ^ ((uint32_t)year * 365);

  int canopyOffset = (seed % 11) - 5;           // -5 to +5 px
  int stemOffset   = ((seed >> 5) % 11) - 5;    // -5 to +5 px
  int leftShift    = ((seed >> 10) % 15) - 7;   // -7 to +7 px
  int rightShift   = ((seed >> 15) % 15) - 7;   // -7 to +7 px
  int apertureType = (seed >> 20) % 3;          // 0: brackets, 1: chevrons, 2: crosshairs

  int barRightX   = 150 + canopyOffset;
  int stemBottomY = (quadrant == 1 || quadrant == 3) ? (160 + stemOffset) : (130 + stemOffset);
  int railXStart  = 38 + leftShift;
  int railXEnd    = 166 + rightShift;
  if (railXStart < 20) railXStart = 20;
  if (railXEnd > 185) railXEnd = 185;

  // Hour 2: Inverted Polarity Realm (White on Black substrate)
  bool isInverted = (subHour == 2);
  uint16_t bgColor = isInverted ? GxEPD_BLACK : GxEPD_WHITE;
  uint16_t fgColor = isInverted ? GxEPD_WHITE : GxEPD_BLACK;

  display.fillScreen(bgColor);

  // 3. Adaptive Crossing Rail Elevation (Y)
  // Q0 (12-2): center Y = 100
  // Q1 (3-5):  35% from bottom Y = 130
  // Q2 (6-8):  center Y = 100
  // Q3 (9-11): 35% from top Y = 70
  int railY = 100;
  if (quadrant == 1) railY = 130;
  else if (quadrant == 3) railY = 70;

  // 4. Minute Cursor Trajectory & Direction
  float minProgress = (float)minute / 59.0f;
  if (minProgress < 0.0f) minProgress = 0.0f;
  if (minProgress > 1.0f) minProgress = 1.0f;

  int railLen = railXEnd - railXStart;
  int activeCursorX;
  bool movingRight;

  if (subHour == 0) {
    activeCursorX = railXStart + (int)(minProgress * railLen);
    movingRight = true;
  } else if (subHour == 1) {
    // Hour 1: Eraser moves Right to Left
    activeCursorX = railXEnd - (int)(minProgress * railLen);
    movingRight = false;
  } else {
    // Hour 2: Inverted stroke moves Left to Right
    activeCursorX = railXStart + (int)(minProgress * railLen);
    movingRight = true;
  }

  // ----------------------------------------------------
  // LAYER 1: THE CROSSING RAIL (Pure 1px Solid Horizon - Always Visible)
  // ----------------------------------------------------
  for (int rx = railXStart; rx <= railXEnd; rx++) {
    display.drawPixel(rx, railY, fgColor);
  }

  // ----------------------------------------------------
  // LAYER 2: MINUTE LINE & ADDITIVE STOCHASTIC GHOST TAIL
  // ----------------------------------------------------
  if (subHour == 0) {
    // Hour 0: Solid stroke (3px height) advancing L -> R
    for (int lx = railXStart; lx <= activeCursorX; lx++) {
      display.drawPixel(lx, railY - 1, fgColor);
      display.drawPixel(lx, railY, fgColor);
      display.drawPixel(lx, railY + 1, fgColor);
    }
  } else if (subHour == 1) {
    // Hour 1: Re-entry - remaining solid stroke before cursor
    for (int lx = railXStart; lx <= activeCursorX; lx++) {
      display.drawPixel(lx, railY - 1, fgColor);
      display.drawPixel(lx, railY, fgColor);
      display.drawPixel(lx, railY + 1, fgColor);
    }
    // Dissolving gradient ghost tail behind the receding cursor
    // Deposited on top (railY - 1 and railY + 1) without touching the 1px center rail
    const float tailLength = 50.0f;
    for (int lx = activeCursorX + 1; lx <= railXEnd; lx++) {
      float dist = (float)(lx - activeCursorX);
      float progress = dist / tailLength;
      if (progress > 1.0f) progress = 1.0f;

      float density = 0.55f * (1.0f - progress);
      drawStochasticDustPixel(display, lx, railY - 1, density, fgColor);
      drawStochasticDustPixel(display, lx, railY + 1, density, fgColor);
    }
  } else {
    // Hour 2: Inverted paradox realm (Black substrate, White markings)
    // Solid inverted stroke advancing L -> R
    for (int lx = railXStart; lx <= activeCursorX; lx++) {
      display.drawPixel(lx, railY - 1, fgColor);
      display.drawPixel(lx, railY, fgColor);
      display.drawPixel(lx, railY + 1, fgColor);
    }
    // Trailing 30px white dust wake behind inverted cursor
    for (int lx = activeCursorX - 30; lx <= activeCursorX; lx++) {
      if (lx < railXStart) continue;
      float dist = (float)(activeCursorX - lx);
      float density = 0.40f * (1.0f - dist / 30.0f);
      drawStochasticDustPixel(display, lx, railY - 1, density, fgColor);
      drawStochasticDustPixel(display, lx, railY + 1, density, fgColor);
    }
  }

  // Ensure 1-pixel center line is 100% solid and unbroken across full rail
  for (int rx = railXStart; rx <= railXEnd; rx++) {
    display.drawPixel(rx, railY, fgColor);
  }

  // ----------------------------------------------------
  // LAYER 3: SOLID MINUTE SQUARE & DIRECTION DOT
  // ----------------------------------------------------
  const int sqHalf = 3; // 7x7 square
  for (int cx = activeCursorX - sqHalf; cx <= activeCursorX + sqHalf; cx++) {
    for (int cy = railY - sqHalf; cy <= railY + sqHalf; cy++) {
      display.drawPixel(cx, cy, fgColor);
    }
  }

  // Leading Micro-Dot (3x3 on top of square)
  int dotOffsetX = movingRight ? (sqHalf - 1) : (-sqHalf + 1);
  int dotX = activeCursorX + dotOffsetX;
  int dotY = railY - sqHalf - 3;
  for (int dx = dotX - 1; dx <= dotX + 1; dx++) {
    for (int dy = dotY - 1; dy <= dotY + 1; dy++) {
      display.drawPixel(dx, dy, fgColor);
    }
  }

  // ----------------------------------------------------
  // LAYER 4: AGENTIAL CUT (Wrist Tilt Excitation Aperture)
  // ----------------------------------------------------
  if (isObservedWake) {
    const int r = 10; // excitation distance from minute cursor
    if (apertureType == 0) {
      // Orthogonal Calipers [  ] (Enlarged & Bold)
      for (int dy = -sqHalf - 6; dy <= sqHalf + 6; dy++) {
        display.drawPixel(activeCursorX - sqHalf - r, railY + dy, fgColor);
        display.drawPixel(activeCursorX - sqHalf - r - 1, railY + dy, fgColor);
        display.drawPixel(activeCursorX + sqHalf + r, railY + dy, fgColor);
        display.drawPixel(activeCursorX + sqHalf + r + 1, railY + dy, fgColor);
      }
      for (int t = 0; t <= 3; t++) {
        display.drawPixel(activeCursorX - sqHalf - r + t, railY - sqHalf - 6, fgColor);
        display.drawPixel(activeCursorX - sqHalf - r + t, railY + sqHalf + 6, fgColor);
        display.drawPixel(activeCursorX + sqHalf + r - t, railY - sqHalf - 6, fgColor);
        display.drawPixel(activeCursorX + sqHalf + r - t, railY + sqHalf + 6, fgColor);
      }
    } else if (apertureType == 1) {
      // Stepped Chevrons <  > (Enlarged & Bold)
      for (int d = 0; d <= 7; d++) {
        display.drawPixel(activeCursorX - sqHalf - r - d, railY - d, fgColor);
        display.drawPixel(activeCursorX - sqHalf - r - d, railY + d, fgColor);
        display.drawPixel(activeCursorX - sqHalf - r - d - 1, railY - d, fgColor);
        display.drawPixel(activeCursorX - sqHalf - r - d - 1, railY + d, fgColor);

        display.drawPixel(activeCursorX + sqHalf + r + d, railY - d, fgColor);
        display.drawPixel(activeCursorX + sqHalf + r + d, railY + d, fgColor);
        display.drawPixel(activeCursorX + sqHalf + r + d + 1, railY - d, fgColor);
        display.drawPixel(activeCursorX + sqHalf + r + d + 1, railY + d, fgColor);
      }
    } else {
      // Reticle Crosshairs (Enlarged & Bold)
      for (int dy = -sqHalf - 7; dy <= sqHalf + 7; dy++) {
        display.drawPixel(activeCursorX - sqHalf - r, railY + dy, fgColor);
        display.drawPixel(activeCursorX - sqHalf - r - 1, railY + dy, fgColor);
        display.drawPixel(activeCursorX + sqHalf + r, railY + dy, fgColor);
        display.drawPixel(activeCursorX + sqHalf + r + 1, railY + dy, fgColor);
      }
      for (int dx = -5; dx <= 5; dx++) {
        display.drawPixel(activeCursorX + dx, railY - sqHalf - r, fgColor);
        display.drawPixel(activeCursorX + dx, railY - sqHalf - r - 1, fgColor);
        display.drawPixel(activeCursorX + dx, railY + sqHalf + r, fgColor);
        display.drawPixel(activeCursorX + dx, railY + sqHalf + r + 1, fgColor);
      }
    }
  }

  // ----------------------------------------------------
  // LAYER 5: THE PRIMARY DISTINCTION (Spencer-Brown Mark)
  // ----------------------------------------------------
  float subHourProgress = (float)subHour + minProgress;
  int stemX = 84 + (int)((subHourProgress / 2.0f) * 32.0f);
  const int cornerY = (quadrant == 1 || quadrant == 3) ? 65 : 35;
  const int halfT = 4; // 8px stroke thickness

  // 5A. Horizontal Canopy Bar
  for (int x = stemX - halfT; x <= barRightX; x++) {
    for (int y = cornerY - halfT; y <= cornerY + halfT; y++) {
      int px, py;
      mapQuadrantCoord(x, y, quadrant, px, py);
      display.drawPixel(px, py, fgColor);
    }
  }

  // 5B. Vertical Cleaving Stem
  for (int y = cornerY - halfT; y <= stemBottomY; y++) {
    for (int x = stemX - halfT; x <= stemX + halfT; x++) {
      int px, py;
      mapQuadrantCoord(x, y, quadrant, px, py);
      display.drawPixel(px, py, fgColor);
    }
  }
}

// =========================================================================
// WATCHY FACE DISPATCHER
// =========================================================================
void WatchyNow::drawFaceNow(int variant, int batt, int face, int cur_face, int count, float movement) {
  if (face == 0) {
    // Mode 0: Primary Spencer-Brown Re-Entry Timepiece
    drawReEntryFace(
      display,
      currentTime.Hour,
      currentTime.Minute,
      currentTime.Day,
      currentTime.Month,
      tmYearToCalendar(currentTime.Year),
      false
    );
  } else {
    // Mode 1: Classic Digital / Diagnostic Fallback
    display.fillScreen(GxEPD_WHITE);
    display.setTextColor(GxEPD_BLACK);
    display.setFont(&monofonto28pt7b);

    int displayHour = (currentTime.Hour % 12 == 0) ? 12 : (currentTime.Hour % 12);
    char buf[16];

    display.setCursor(65, 85);
    snprintf(buf, sizeof(buf), "%02d", displayHour);
    display.print(buf);

    display.setCursor(65, 135);
    snprintf(buf, sizeof(buf), "%02d", currentTime.Minute);
    display.print(buf);

    display.setFont(&monofonto8pt7b);
    display.setCursor(85, 160);
    display.print(currentTime.Hour < 12 ? "AM" : "PM");

    // Battery Indicator
    display.setFont(&monofonto6pt7b);
    display.setCursor(160, 190);
    if (batt <= 0) display.print("---");
    else if (batt == 1) display.print("--0");
    else if (batt == 2) display.print("-00");
    else display.print("000");

    // Date & Signature
    display.setFont(&monofonto6pt7b);
    display.setCursor(10, 190);
    snprintf(buf, sizeof(buf), "%02d.%02d.%04d", currentTime.Day, currentTime.Month, tmYearToCalendar(currentTime.Year));
    display.print(buf);

    uint32_t signature = generateSignature();
    display.setCursor(10, 20);
    snprintf(buf, sizeof(buf), "S#ID: %08X", signature);
    display.print(buf);
  }
}

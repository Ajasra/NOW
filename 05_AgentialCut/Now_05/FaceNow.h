#include <math.h>
#include "faces.h"

#ifndef PI
#define PI 3.14159265358979323846
#endif

// Helper function for random float between min and max
float randomFloat(float min, float max) {
  return min + (max - min) * (random(0, 10000) / 10000.0);
}

// Grid visualization constants
const int GRID_WIDTH = 200;
const int GRID_HEIGHT = 200;

// Draw a line using Bresenham's algorithm with optional thickness
template<typename DisplayType>
void drawLine(DisplayType& display, float x0, float y0, float x1, float y1, uint16_t color, int lineWidth = 1) {
  int x0_int = (int)x0;
  int y0_int = (int)y0;
  int x1_int = (int)x1;
  int y1_int = (int)y1;
  
  int dx = abs(x1_int - x0_int);
  int dy = abs(y1_int - y0_int);
  int sx = x0_int < x1_int ? 1 : -1;
  int sy = y0_int < y1_int ? 1 : -1;
  int err = dx - dy;
  
  int x = x0_int;
  int y = y0_int;
  
  // Calculate perpendicular direction for thick lines using floating point
  float perpX = 0, perpY = 0;
  if (lineWidth > 1) {
    float fdx = x1 - x0;
    float fdy = y1 - y0;
    float len = sqrt(fdx * fdx + fdy * fdy);
    if (len > 0.001) {
      // Perpendicular vector normalized (rotate 90 degrees: (-dy, dx))
      perpX = -fdy / len;
      perpY = fdx / len;
    }
  }
  
  while (true) {
    // Draw line with thickness
    if (lineWidth > 1 && (perpX != 0 || perpY != 0)) {
      // Draw multiple pixels perpendicular to the line
      int halfWidth = lineWidth / 2;
      for (int i = -halfWidth; i <= halfWidth; i++) {
        int px = x + (int)(perpX * i + 0.5);
        int py = y + (int)(perpY * i + 0.5);
        if (px >= 0 && px < GRID_WIDTH && py >= 0 && py < GRID_HEIGHT) {
          display.drawPixel(px, py, color);
        }
      }
    } else {
      // Single pixel line
      if (x >= 0 && x < GRID_WIDTH && y >= 0 && y < GRID_HEIGHT) {
        display.drawPixel(x, y, color);
      }
    }
    
    if (x == x1_int && y == y1_int) break;
    
    int e2 = 2 * err;
    if (e2 > -dy) {
      err -= dy;
      x += sx;
    }
    if (e2 < dx) {
      err += dx;
      y += sy;
    }
  }
}

// Helper function to map a value from one range to another (like p5.js map)
float mapValue(float value, float inMin, float inMax, float outMin, float outMax) {
  return (value - inMin) * (outMax - outMin) / (inMax - inMin) + outMin;
}

// Structure for 2D point
struct Point2D {
  float x;
  float y;
};

// Draws repeated line patterns across the screen (converted from p5.js)
// Creates angular lines with consistent angle
template<typename DisplayType>
void drawLinePatterns(DisplayType& display, int value, float minSpacing, float maxSpacing, int maxN, float angleOffset, int numPointsPerLine, float colorIntensity, int lineWidth = 1) {
  const int width = GRID_WIDTH;
  const int height = GRID_HEIGHT;
  
  // Set color based on intensity (0-1)
  uint16_t lineColor = DARKMODE ? GxEPD_WHITE : GxEPD_BLACK;
  // For grayscale effect, we could adjust brightness, but e-ink displays typically only support black/white
  // So we'll use full color for now
  
  // Base angle for all lines (can be offset)
  // If angleOffset is 0, uses default PI/5; otherwise uses the provided angle
  float lineAngle = (angleOffset == 0.0) ? PI / 5.0 : angleOffset;
  
  // Spacing between parallel lines
  float spacing = mapValue(cos(value * PI / maxN), -1.0, 1.0, minSpacing, maxSpacing);
  
  // Calculate line direction
  float dx = cos(lineAngle);
  float dy = sin(lineAngle);
  
  // Calculate perpendicular direction for spacing
  float perpDx = -dy;
  float perpDy = dx;
  
  // Calculate the perpendicular distance from each corner to a reference line
  float offsets[4];
  offsets[0] = 0;
  offsets[1] = width * perpDx;
  offsets[2] = width * perpDx + height * perpDy;
  offsets[3] = height * perpDy;
  
  float minOffset = offsets[0];
  float maxOffset = offsets[0];
  for (int i = 1; i < 4; i++) {
    if (offsets[i] < minOffset) minOffset = offsets[i];
    if (offsets[i] > maxOffset) maxOffset = offsets[i];
  }
  
  // Calculate value effect: maximum at maxN/2, zero at 0 and maxN
  float valueEffect = (cos((value - maxN / 2.0) * PI / (maxN / 2.0)) + 1.0) * 0.5;
  
  // Base spacing and variation amplitude
  float baseSpacing = spacing;
  float spacingVariation = baseSpacing * 0.5;
  float spacingVariationRatio = spacingVariation / baseSpacing;
  
  // Add padding to ensure full coverage
  float padding = baseSpacing * 2.0;
  minOffset -= padding;
  maxOffset += padding;
  
  // Pre-calculate extend distance and offset range
  float extendDist = sqrt(width * width + height * height) * 2.0;
  float offsetRange = maxOffset - minOffset;
  float invOffsetRange = 1.0 / offsetRange;
  
  // Edge intersection thresholds
  float dyAbs = abs(dy);
  float dxAbs = abs(dx);
  float dyThreshold = 0.0001;
  float dxThreshold = 0.0001;
  
  // Draw lines with variable spacing
  float currentOffset = minOffset;
  int numLines = 0;
  const int maxLines = 500; // Safety limit
  
  while (currentOffset < maxOffset && numLines < maxLines) {
    // Calculate spacing variation based on position along perpendicular axis
    float positionFactor = (currentOffset - minOffset) * invOffsetRange;
    float spacingMultiplier = 1.0 + valueEffect * spacingVariationRatio * sin(positionFactor * PI * 4.0);
    float actualSpacing = baseSpacing * spacingMultiplier;
    
    // Create a long line that definitely crosses the canvas
    float linePointX = currentOffset * perpDx;
    float linePointY = currentOffset * perpDy;
    
    float p1x = linePointX - dx * extendDist;
    float p1y = linePointY - dy * extendDist;
    float p2x = linePointX + dx * extendDist;
    float p2y = linePointY + dy * extendDist;
    
    // Find intersections with all four edges
    Point2D intersections[4];
    int intersectionCount = 0;
    float p2yMinusP1y = p2y - p1y;
    float p2xMinusP1x = p2x - p1x;
    
    // Top edge: y = 0
    if (dyAbs > dyThreshold) {
      float t = -p1y / p2yMinusP1y;
      if (t >= 0 && t <= 1) {
        float x = p1x + t * p2xMinusP1x;
        if (x >= 0 && x <= width) {
          intersections[intersectionCount].x = x;
          intersections[intersectionCount].y = 0;
          intersectionCount++;
        }
      }
    }
    
    // Bottom edge: y = height
    if (dyAbs > dyThreshold) {
      float t = (height - p1y) / p2yMinusP1y;
      if (t >= 0 && t <= 1) {
        float x = p1x + t * p2xMinusP1x;
        if (x >= 0 && x <= width) {
          intersections[intersectionCount].x = x;
          intersections[intersectionCount].y = height;
          intersectionCount++;
        }
      }
    }
    
    // Left edge: x = 0
    if (dxAbs > dxThreshold) {
      float t = -p1x / p2xMinusP1x;
      if (t >= 0 && t <= 1) {
        float y = p1y + t * p2yMinusP1y;
        if (y >= 0 && y <= height) {
          intersections[intersectionCount].x = 0;
          intersections[intersectionCount].y = y;
          intersectionCount++;
        }
      }
    }
    
    // Right edge: x = width
    if (dxAbs > dxThreshold) {
      float t = (width - p1x) / p2xMinusP1x;
      if (t >= 0 && t <= 1) {
        float y = p1y + t * p2yMinusP1y;
        if (y >= 0 && y <= height) {
          intersections[intersectionCount].x = width;
          intersections[intersectionCount].y = y;
          intersectionCount++;
        }
      }
    }
    
    // Draw line if we have at least 2 intersection points
    if (intersectionCount >= 2) {
      // Use the two points that are farthest apart
      Point2D p1 = intersections[0];
      Point2D p2 = intersections[1];
      float maxDist = 0;
      
      // Find farthest pair if more than 2 points
      if (intersectionCount > 2) {
        for (int i = 0; i < intersectionCount; i++) {
          for (int j = i + 1; j < intersectionCount; j++) {
            float dx_dist = intersections[i].x - intersections[j].x;
            float dy_dist = intersections[i].y - intersections[j].y;
            float distance = sqrt(dx_dist * dx_dist + dy_dist * dy_dist);
            if (distance > maxDist) {
              maxDist = distance;
              p1 = intersections[i];
              p2 = intersections[j];
            }
          }
        }
      }
      
      // Draw line with specified number of dashes
      if (numPointsPerLine > 1) {
        // Draw dashed line - divide line into dashes
        float segDx = p2.x - p1.x;
        float segDy = p2.y - p1.y;
        int numSegments = numPointsPerLine * 2 - 1;
        float invNumSegments = 1.0 / numSegments;
        
        // Draw dashes
        for (int i = 0; i < numPointsPerLine; i++) {
          float startT = (i * 2) * invNumSegments;
          float endT = (i * 2 + 1) * invNumSegments;
          
          drawLine(display,
            p1.x + startT * segDx,
            p1.y + startT * segDy,
            p1.x + endT * segDx,
            p1.y + endT * segDy,
            lineColor,
            lineWidth);
        }
      } else {
        // Draw single line directly
        drawLine(display, p1.x, p1.y, p2.x, p2.y, lineColor, lineWidth);
      }
    }
    
    // Move to next line position with variable spacing
    currentOffset += actualSpacing;
    numLines++;
  }
}

// Draw the grid visualization (converted from p5.js sketch.js)
template<typename DisplayType>
void drawGridVisualization(DisplayType& display, int hours, int minutes, int day, int month) {
  // Calculate day seed (equivalent to dayYear in p5.js)
  int dayYear = day + month * 30;
  
  // Set random seed for consistent daily patterns
  randomSeed(dayYear);
  
  // Generate random base angle for the day (0 to 2*PI radians for full rotation)
  // This gives each day a unique line angle
  float dailyAngle = randomFloat(0.0, 2.0 * PI);
  
  // Generate random spacing for hour lines (equivalent to p5.js random(10, 20) and random(40, 50))
  float minSpacing = randomFloat(10.0, 20.0);
  float maxSpacing = randomFloat(40.0, 50.0);
  
  // Draw hour line patterns (24 max, color=1, numPointsPerLine=1, thicker lines)
  drawLinePatterns(display, hours, minSpacing, maxSpacing, 24, dailyAngle, 1, 1.0, 3);
  
  // Generate random spacing for minute lines (equivalent to p5.js random(5, 10) and random(10, 20))
  float minSpacing1 = randomFloat(5.0, 10.0);
  float maxSpacing1 = randomFloat(20.0, 30.0);
  
  // Draw minute line patterns (60 max, color=0.5, numPointsPerLine=1, thinner lines)
  // Note: e-ink displays typically only support black/white, so we use line thickness instead of gray
  drawLinePatterns(display, minutes, minSpacing1, maxSpacing1, 60, dailyAngle, 1, 0.5, 1);
}


void WatchyNow::drawFaceNow(int variant, int batt, int face, int cur_face, int count, float movement) {

  display.fillScreen(DARKMODE ? GxEPD_BLACK : GxEPD_WHITE);

  int cur_time =  currentTime.Hour * 60 + currentTime.Minute;

  int show_h = int(cur_time / 60.0);
  int show_m = cur_time - show_h * 60;
  if(show_h > 24){
    show_h = show_h - 24;
  }
  if(show_m < 0){
    show_h = 23;
    show_m = show_m + 60;
  }

  if(face == 0){

    if(cur_face == 0){

      display.setFont(&monofonto28pt7b);
      display.setTextColor(DARKMODE ? GxEPD_WHITE : GxEPD_BLACK);
      display.setCursor(60, 120);
      display.print("NOW");

    }else{
      
      // Draw grid visualization
      drawGridVisualization(display, currentTime.Hour, currentTime.Minute, currentTime.Day, currentTime.Month);

    }

  }else if(face == 1){

    // real time
    display.setTextColor(DARKMODE ? GxEPD_WHITE : GxEPD_BLACK);
    display.setFont(&monofonto28pt7b);
    display.setCursor(70, 85);
    int displayHour;
    if(HOUR_12_24==12){
      displayHour = ((show_h+11)%12)+1;
    } else {
      displayHour = show_h;
    }
    if(displayHour < 10){
        display.print("0");
    }
    display.print(displayHour);
    display.setCursor(70, 135);
    if(show_m < 10){
        display.print("0");
    }
    display.print(show_m);
    display.setFont(&monofonto8pt7b);
    display.setCursor(90, 160);
    display.print(currentTime.Hour < 11 ? "AM" : "PM");

    display.setFont(&monofonto6pt7b);
    display.setCursor(170, 190);
    if(batt == 0){
      display.print("---");
    }else if(batt == 1){
      display.print("--0");
    }else if(batt == 2){
      display.print("-00");
    }else if(batt == 3){
      display.print("000");
    }

    display.setFont(&monofonto8pt7b);
    display.setCursor(10, 190);
    display.print(currentTime.Day);
    display.print(".");
    display.print(currentTime.Month);
    display.print(".");
    display.print(tmYearToCalendar(currentTime.Year));
    display.print(" ");
    display.print(currentTime.Hour);
    display.print(":");
    display.print(currentTime.Minute);

    uint32_t signature = generateSignature();
    char signatureHex[11];
    sprintf(signatureHex, "%08X", signature);

    display.setCursor(10, 20);
    display.print("S#ID: ");
    display.print(signatureHex);

  //   String deviceId = getDeviceId();
  //   display.setCursor(10, 40);
  //   display.print(deviceId);
  // }

  }

}
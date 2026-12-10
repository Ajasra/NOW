#include <math.h>
#include "faces.h"

long remap(long x, long in_min, long in_max, long out_min, long out_max) {
  return (x - in_min) * (out_max - out_min) / (in_max - in_min) + out_min;
}

// Helper function for linear interpolation (lerp)
float lerpA(float a, float b, float t) {
  return a + (b - a) * t;
}

// Helper function for random float between min and max
float randomFloat(float min, float max) {
  return min + (max - min) * (random(0, 10000) / 10000.0);
}

// Structure for 2D position
struct Position {
  float x;
  float y;
};

// Structure for line endpoints
struct LineData {
  float x1;
  float y1;
  float x2;
  float y2;
  int usedCircles[2];
};

// Grid visualization constants
const int GRID_WIDTH = 200;
const int GRID_HEIGHT = 200;
const int GRID_MARGIN = 25;
const int GRID_ROWS = 4;
const int GRID_COLS = 4;
const int TOTAL_CIRCLES = GRID_ROWS * GRID_COLS;
const int CIRCLE_SIZE = 10;
const int MAX_LINES = 5; // Maximum number of lines (minutes/10 max is 5)

// RTC_DATA_ATTR variables for persistence across deep sleep
RTC_DATA_ATTR Position randomPositions[TOTAL_CIRCLES];
RTC_DATA_ATTR int lastDaySeed = -1;

// Function to initialize ordered grid positions
void initializeOrderedPositions(Position* orderedPositions) {
  const float spacingX = (float)GRID_WIDTH / GRID_COLS;
  const float spacingY = (float)GRID_HEIGHT / GRID_ROWS;
  
  for (int row = 0; row < GRID_ROWS; row++) {
    for (int col = 0; col < GRID_COLS; col++) {
      int index = row * GRID_COLS + col;
      orderedPositions[index].x = GRID_MARGIN + col * spacingX;
      orderedPositions[index].y = GRID_MARGIN + row * spacingY;
    }
  }
}

// Generate daily random positions based on day seed
void generateDailyRandomPositions(Position* randomPos, int daySeed) {
  randomSeed(daySeed);
  
  const int padding = 50;
  
  for (int i = 0; i < TOTAL_CIRCLES; i++) {
    randomPos[i].x = randomFloat(padding, GRID_WIDTH - padding);
    randomPos[i].y = randomFloat(padding, GRID_HEIGHT - padding);
  }
}

// Update circle positions based on interpolation between ordered and random
void updateCirclePositions(Position* circlePos, Position* orderedPos, Position* randomPos, int hours, int minutes, float mappedMovement) {
  // Calculate interpolation factor based on hours and minutes for smooth transitions
  // 0-12: 0 to 1 (ordered to random)
  // 12-24: 1 to 0 (random to ordered)
  // Include minutes for smooth transitions throughout each hour
  float totalHours = hours + minutes / 60.0;
  float t;
  if (totalHours <= 12.0) {
    t = totalHours / 12.0; // 0 at midnight, 1 at noon
  } else {
    t = (24.0 - totalHours) / 12.0; // 1 at noon, 0 at midnight
  }
  
  // Add mappedMovement to increase randomness (movement makes circles more random)
  t += mappedMovement;
  
  // Ensure t stays within [0, 1] range
  if (t < 0.0) t = 0.0;
  t = pow(t, 1.6);
  // if (t > 1.0) t = 1.0;
  
  // Interpolate between ordered and random positions
  for (int i = 0; i < TOTAL_CIRCLES; i++) {
    circlePos[i].x = lerpA(orderedPos[i].x, randomPos[i].x, t);
    circlePos[i].y = lerpA(orderedPos[i].y, randomPos[i].y, t);
  }
}

// Calculate line endpoints that extend beyond screen boundaries
LineData calculateLineEndpoints(Position p1, Position p2) {
  LineData line;
  
  // Calculate direction vector from p1 to p2
  float dx = p2.x - p1.x;
  float dy = p2.y - p1.y;
  float len = sqrt(dx * dx + dy * dy);
  
  // Handle case where points are too close
  if (len < 0.001) {
    line.x1 = p1.x - 1000;
    line.y1 = p1.y - 1000;
    line.x2 = p1.x + 1000;
    line.y2 = p1.y + 1000;
    return line;
  }
  
  // Normalize direction vector
  float dirX = dx / len;
  float dirY = dy / len;
  
  // Extend line far beyond screen boundaries
  const float extend = 2000;
  
  line.x1 = p1.x - dirX * extend;
  line.y1 = p1.y - dirY * extend;
  line.x2 = p2.x + dirX * extend;
  line.y2 = p2.y + dirY * extend;
  
  return line;
}

// Update line endpoints based on current circle positions
void updateLines(LineData* lines, int numLines, Position* circlePos) {
  for (int i = 0; i < numLines; i++) {
    if (lines[i].usedCircles[0] < TOTAL_CIRCLES && lines[i].usedCircles[1] < TOTAL_CIRCLES) {
      Position p1 = circlePos[lines[i].usedCircles[0]];
      Position p2 = circlePos[lines[i].usedCircles[1]];
      LineData endpoints = calculateLineEndpoints(p1, p2);
      
      lines[i].x1 = endpoints.x1;
      lines[i].y1 = endpoints.y1;
      lines[i].x2 = endpoints.x2;
      lines[i].y2 = endpoints.y2;
    }
  }
}

// Generate a single line connecting two circles
LineData generateSingleLine(int lineIndex, int* usedCircles, int usedCount, Position* circlePos, int hours, int minutes, int daySeed) {
  LineData line;
  line.usedCircles[0] = -1;
  line.usedCircles[1] = -1;
  
  const int tensDigit = minutes / 10;
  randomSeed(hours * 100 + tensDigit * 10 + lineIndex + daySeed);
  
  // Get available circles (exclude ones already used)
  int availableCircles[TOTAL_CIRCLES];
  int availableCount = 0;
  
  for (int j = 0; j < TOTAL_CIRCLES; j++) {
    bool isUsed = false;
    for (int k = 0; k < usedCount; k++) {
      if (usedCircles[k] == j) {
        isUsed = true;
        break;
      }
    }
    if (!isUsed) {
      availableCircles[availableCount++] = j;
    }
  }
  
  // Need at least 2 available circles
  if (availableCount < 2) {
    return line;
  }
  
  // Randomly select first circle
  int index1 = random(0, availableCount);
  int circleIndex1 = availableCircles[index1];
  
  // Remove first circle from available list
  for (int i = index1; i < availableCount - 1; i++) {
    availableCircles[i] = availableCircles[i + 1];
  }
  availableCount--;
  
  // Randomly select second circle
  int index2 = random(0, availableCount);
  int circleIndex2 = availableCircles[index2];
  
  Position p1 = circlePos[circleIndex1];
  Position p2 = circlePos[circleIndex2];
  
  LineData endpoints = calculateLineEndpoints(p1, p2);
  endpoints.usedCircles[0] = circleIndex1;
  endpoints.usedCircles[1] = circleIndex2;
  
  return endpoints;
}

// Generate all lines based on minutes tens digit
void generateLines(LineData* lines, int* numLines, Position* circlePos, int hours, int minutes, int daySeed) {
  int targetNumLines = minutes / 10;
  
  if (targetNumLines > MAX_LINES) {
    targetNumLines = MAX_LINES;
  }
  
  int currentNumLines = *numLines;
  
  // If we need fewer lines, remove from the end
  if (targetNumLines < currentNumLines) {
    *numLines = targetNumLines;
    return;
  }
  
  // If we need more lines, keep existing ones and add new ones
  if (targetNumLines > currentNumLines) {
    // Get circles already used by existing lines - preserve existing lines
    int usedCircles[TOTAL_CIRCLES];
    int usedCount = 0;
    
    // Mark circles used by existing lines (these lines stay the same)
    for (int i = 0; i < currentNumLines; i++) {
      if (lines[i].usedCircles[0] != -1 && lines[i].usedCircles[1] != -1) {
        usedCircles[usedCount++] = lines[i].usedCircles[0];
        usedCircles[usedCount++] = lines[i].usedCircles[1];
      }
    }
    
    // Generate only the new lines (preserve existing ones)
    for (int i = currentNumLines; i < targetNumLines; i++) {
      LineData newLine = generateSingleLine(i, usedCircles, usedCount, circlePos, hours, minutes, daySeed);
      if (newLine.usedCircles[0] != -1) {
        lines[i] = newLine;
        usedCircles[usedCount++] = newLine.usedCircles[0];
        usedCircles[usedCount++] = newLine.usedCircles[1];
      }
    }
    
    *numLines = targetNumLines;
    return; // Important: return here to avoid regenerating existing lines
  }
  
  // If numLines is 0 or we're initializing, generate all lines
  if (targetNumLines > 0 && currentNumLines == 0) {
    int usedCircles[TOTAL_CIRCLES];
    int usedCount = 0;
    
    for (int i = 0; i < targetNumLines; i++) {
      LineData newLine = generateSingleLine(i, usedCircles, usedCount, circlePos, hours, minutes, daySeed);
      if (newLine.usedCircles[0] != -1) {
        lines[i] = newLine;
        usedCircles[usedCount++] = newLine.usedCircles[0];
        usedCircles[usedCount++] = newLine.usedCircles[1];
      }
    }
    
    *numLines = targetNumLines;
  }
  
  // If targetNumLines == currentNumLines, do nothing - preserve existing lines
}

// Generate filled circles based on hours
void generateFilledCircles(bool* filledCircles, int hours, int daySeed) {
  // Initialize all to false
  for (int i = 0; i < TOTAL_CIRCLES; i++) {
    filledCircles[i] = false;
  }
  
  randomSeed(hours + daySeed);
  
  // Calculate number of circles to fill based on hours
  int circlesToFill;
  if (hours <= 12) {
    circlesToFill = hours;
  } else {
    circlesToFill = 24 - hours;
  }
  
  if (circlesToFill > TOTAL_CIRCLES) {
    circlesToFill = TOTAL_CIRCLES;
  }
  if (circlesToFill < 0) {
    circlesToFill = 0;
  }
  
  // Create array of all circle indices
  int allIndices[TOTAL_CIRCLES];
  for (int i = 0; i < TOTAL_CIRCLES; i++) {
    allIndices[i] = i;
  }
  
  // Randomly select circles to fill
  int remaining = TOTAL_CIRCLES;
  for (int i = 0; i < circlesToFill; i++) {
    int randomIndex = random(0, remaining);
    int circleIndex = allIndices[randomIndex];
    filledCircles[circleIndex] = true;
    
    // Remove selected index from array
    for (int j = randomIndex; j < remaining - 1; j++) {
      allIndices[j] = allIndices[j + 1];
    }
    remaining--;
  }
}

// Draw a line using Bresenham's algorithm
template<typename DisplayType>
void drawLine(DisplayType& display, float x0, float y0, float x1, float y1, uint16_t color) {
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
  
  while (true) {
    // Only draw pixels within screen bounds
    if (x >= 0 && x < GRID_WIDTH && y >= 0 && y < GRID_HEIGHT) {
      display.drawPixel(x, y, color);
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

// Draw the grid visualization
template<typename DisplayType>
void drawGridVisualization(DisplayType& display, int hours, int minutes, int day, int month, float mappedMovement) {
  // Calculate day seed using watch time data directly
  int daySeed = day + month * 30;
  
  // Initialize random positions if not already done for this day
  if (lastDaySeed != daySeed) {
    generateDailyRandomPositions(randomPositions, daySeed);
    lastDaySeed = daySeed;
  }
  
  // Initialize ordered positions
  Position orderedPositions[TOTAL_CIRCLES];
  initializeOrderedPositions(orderedPositions);
  
  // Calculate interpolated circle positions
  Position circlePositions[TOTAL_CIRCLES];
  updateCirclePositions(circlePositions, orderedPositions, randomPositions, hours, minutes, mappedMovement);
  
  // Generate lines
  static LineData lines[MAX_LINES];
  static int numLines = 0;
  generateLines(lines, &numLines, circlePositions, hours, minutes, daySeed);
  
  // Update line positions based on current circle positions
  updateLines(lines, numLines, circlePositions);
  
  // Generate filled circles
  bool filledCircles[TOTAL_CIRCLES];
  generateFilledCircles(filledCircles, hours, daySeed);
  
  // Draw lines first (behind circles)
  uint16_t lineColor = DARKMODE ? GxEPD_WHITE : GxEPD_BLACK;
  for (int i = 0; i < numLines; i++) {
    drawLine(display, lines[i].x1, lines[i].y1, lines[i].x2, lines[i].y2, lineColor);
  }
  
  // Draw circles
  uint16_t circleColor = DARKMODE ? GxEPD_WHITE : GxEPD_BLACK;
  uint16_t backgroundColor = DARKMODE ? GxEPD_BLACK : GxEPD_WHITE;
  
  for (int i = 0; i < TOTAL_CIRCLES; i++) {
    int x = (int)circlePositions[i].x;
    int y = (int)circlePositions[i].y;
    
    if (filledCircles[i]) {
      // Draw filled circle with foreground color (opaque, hides lines behind)
      display.fillCircle(x, y, CIRCLE_SIZE / 2, circleColor);
    } else {
      // Draw empty circle filled with background color (opaque, hides lines behind)
      display.fillCircle(x, y, CIRCLE_SIZE / 2 + 1, circleColor);
      display.fillCircle(x, y, CIRCLE_SIZE / 2, backgroundColor);
    }
  }
}


void WatchyNow::drawFaceNow(int variant, int batt, int face, int cur_face, int count, float movement) {

  // movement here in a range 0-1000+
  // map movement 0-100 to -0.3 to 0 (toward ordered)
  // map movement 100-1000 to 0 to 0.3 (toward random)
  float mappedMovement = 0.0;
  if (movement < 100.0) {
    // Map 0-100 to -0.3 to 0
    mappedMovement = (movement / 100.0) * 0.3 - 0.3;
  } else if (movement >= 1000.0) {
    mappedMovement = 0.3;
  } else {
    // Map 100-1000 to 0 to 0.3
    mappedMovement = (movement - 100.0) * 0.3 / 900.0;
  }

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

    // display.setFont(&monofonto6pt7b);
    // display.setTextColor(DARKMODE ? GxEPD_WHITE : GxEPD_BLACK);
    // display.setCursor(170, 190);
    // display.print(mappedMovement);

    if(cur_face == 0){

      display.setFont(&monofonto28pt7b);
      display.setTextColor(DARKMODE ? GxEPD_WHITE : GxEPD_BLACK);
      display.setCursor(60, 120);
      display.print("NOW");

    }else{
      
      // Draw grid visualization
      drawGridVisualization(display, currentTime.Hour, currentTime.Minute, currentTime.Day, currentTime.Month, mappedMovement);
      // drawGridVisualization(display, 0, 41, currentTime.Day, currentTime.Month);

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
  }

}
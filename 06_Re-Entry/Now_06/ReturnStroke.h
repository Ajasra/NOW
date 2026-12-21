#pragma once

// NOW #06 — Re-Entry (The return stroke). Same 200 x 200 geometry as 06b_reentry.js (rail and ticks omitted on watch).
// Only the present impression is drawn. Residual ink belongs to the panel.
namespace ReturnStroke {
constexpr int left = 16;
constexpr int right = 184;
constexpr int top = 60;
constexpr int rail = 136;
constexpr int minuteWidth = 5;

struct State {
  int stem;
  int tip;
  int distance;
  bool complete;
};

inline int position(int minute) {
  return left + ((right - left) * minute + 30) / 60;
}

inline State stateAt(int minuteOfCycle) {
  const int hourMark = (minuteOfCycle / 60) * 5;
  const int minute = minuteOfCycle % 60;
  const int distance = minute >= hourMark ? minute - hourMark : hourMark - minute;
  // Start complete at twelve and negate once per minute. Deriving the phase
  // from the clock keeps repeated button wakes from advancing the operation.
  return {position(hourMark), position(minute), distance, minuteOfCycle % 2 == 0};
}

template <typename Panel>
void draw(Panel& panel, int hour, int minute, unsigned short ink, unsigned short paper) {
  const int index = (hour % 12) * 60 + minute;
  const State now = stateAt(index);

  panel.fillScreen(paper);

  if (now.distance == 0) {
    // The whole mark vanishes and returns in negative inside the square.
    panel.fillRect(now.stem - 12, rail - 12, 25, 25, ink);
    panel.fillRect(now.stem - 7, rail - 7, 15, 3, paper);
    panel.fillRect(now.stem == left ? now.stem - 7 : now.stem + 5,
                   rail - 7, 3, 15, paper);
    return;
  }

  // The canopy at twelve folds back from the right. During the final
  // five minutes of approach the stem withdraws towards that canopy.
  const int armEnd = now.stem == left ? right : now.stem;
  const int reach = now.distance >= 5 ? 4 : now.distance - 1;
  const int fullFoot = rail + (now.complete ? minuteWidth / 2 : -9);
  const int foot = top + 10 + (reach * (fullFoot - top - 10) + 2) / 4;
  panel.fillRect(left, top, armEnd - left + 1, 11, ink);
  panel.fillRect(now.stem - 5, top, 11, foot - top + 1, ink);
  if (now.complete) {
    const int from = now.stem < now.tip ? now.stem : now.tip;
    const int to = now.stem > now.tip ? now.stem : now.tip;
    panel.fillRect(from, rail - minuteWidth / 2, to - from + 1, minuteWidth, ink);
  }
  panel.fillRect(now.tip - 6, rail - 6, 13, 13, ink);
  const int hole = now.complete ? 1 : 4;
  panel.fillRect(now.tip - hole, rail - hole, 2 * hole + 1, 2 * hole + 1, paper);
}
}  // namespace ReturnStroke

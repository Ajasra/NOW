# NOW: #06 — Re-Entry (*The return stroke*)

![Re-Entry](img/reentry.jpg)

*Did the paradox produce time, or did we introduce time to escape the paradox?*

> *"Draw a distinction. Call it the first distinction. Call the space in which it is drawn the space severed or cloven by the distinction."*  
> — George Spencer-Brown, *Laws of Form* (1969)

> Whenever you are complete, erase yourself.<br>
> Whenever you are absent, complete yourself.

## Concept

**NOW: #06 — Re-Entry** enacts the self-referential paradox of George Spencer-Brown's *Laws of Form* (1969). A distinction that negates its own result ($x = \neg x$) cannot resolve statically; giving the return a delay turns the contradiction into an oscillation ($x(t + 1) = \neg x(t)$).

Every minute, the lower stroke between the hour stem and the minute square alternates between completing the mark and erasing itself:

- At **12:00** (`minuteOfCycle = 0`), the return starts **complete** and flips phase every minute (`minuteOfCycle % 2 == 0`).
- Because the state is derived directly from the RTC time (`(hour % 12) * 60 + minute`), repeated button wakes never advance or invert the phase.
- As the minute square approaches the hour position (`distance < 5` minutes), the vertical stem withdraws upward toward the horizontal canopy.
- At **coincidence** (`distance == 0`: 12:00, 01:05, 02:10, 03:15, 04:20, …, 11:55), the entire mark disappears into a 25×25 square carrying a negative corner cutout inside it.
- The firmware draws only the current 1-bit frame. Any retained ghost of earlier positions comes purely from the physical hysteresis of the e-ink panel.

## Reading the Face

The firmware renders the mark, alternating return stroke, and minute square directly on the 200×200 panel without drawing a reference rail or tick marks:

- **Hour (12-hour cycle):** Follow the corner between the canopy and vertical stem straight down along the horizontal axis (`x = 16` at 12 o'clock through `x = 184` at 60 minutes, in 5-minute steps per hour). At 12 o'clock, the canopy folds back from the right so the horizontal arm remains visible.
- **Minute:** The centre of the minute square (`y = 136`) marks the minute across the same horizontal span (`0`–`59`). When the return stroke is complete, the square shows a small 3×3 inner cutout; when absent, it opens into a larger 9×9 hollow cutout.
- **Coincidence:** When hour and minute meet, the single 25×25 square with an inverted corner cutout gives both readings.
- **Digital info view:** Press **Up** for 12-hour time (`AM`/`PM`), date (`DD.MM.YYYY`), battery level, and `S#ID`.

| Complete (04:30) | Absent (04:11) | Coincidence (04:20, held-ghost preview) |
| --- | --- | --- |
| ![Complete return stroke at 04:30](img/reentry.jpg) | ![Absent return stroke at 04:11](img/reentry_absent.jpg) | ![Coincidence at 04:20 with illustrative e-ink ghosting](img/reentry_2.jpg) |

*Note: `04:30` and `04:11` show the exact 1-bit white-on-black Watchy output. `04:20` adds an illustrative 18% ghost layer of `04:10–04:19` to represent panel retention; the firmware itself draws only the active 1-bit frame.*

## Sketch & Controls

The current Watchy sketch lives in [Now_06/](Now_06/) ([Now_06.ino](Now_06/Now_06.ino) and [ReturnStroke.h](Now_06/ReturnStroke.h)). See [Now_06/README.md](Now_06/README.md) for Arduino IDE build settings and customization options.

| Button on the face | Result |
| --- | --- |
| **Up** | Toggle between the live art face and the digital info view (partial refresh). Auto-returns to the art face on the next minute tick. |
| **Back** | Return to the live art face with a full refresh. |
| **Menu** | Open the standard Watchy menu. |

### Key Parameters

- **Polarity:** Defaults to white on black (`whiteOnBlack = true` in [Now_06.ino](Now_06/Now_06.ino)), matching Aion's polarity. Set to `false` for black on white.
- **Stroke weights:** The main mark is 11 pixels thick; the minute stroke defaults to `minuteWidth = 5` pixels in [ReturnStroke.h](Now_06/ReturnStroke.h) (adjustable, e.g., 3, 5, 7, or 9).
- **NTP offset:** Defaults to UTC+8 (`pool.ntp.org`), matching the other NOW sketches.

## Setup

1. Follow the base Watchy setup from the root [README](../README.md).
2. Open [Now_06/Now_06.ino](Now_06/Now_06.ino) with [ReturnStroke.h](Now_06/ReturnStroke.h) and the supporting headers in the same folder.
3. Hardware target: Watchy v2.0 (ESP32-PICO-D4, 200×200 1.54" GxEPD2 e-ink display).
4. Primary literature: George Spencer-Brown, *Laws of Form* (George Allen and Unwin, London, 1969).

## Earlier Prototype Archive

The earlier #06 prototype (*Intersecting Hook & Re-Entrant Ghost Wave*, which rotated quadrants every 3 hours with a 1 px crossing rail and stochastic ghost tail) is archived locally in `Now_06_old/` (excluded via `.gitignore`). Its prior renders remain in git history.

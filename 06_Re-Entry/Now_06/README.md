# NOW #06 · Re-Entry (*The return stroke*)

*Did the paradox produce time, or did we introduce time to escape the paradox?*

> Whenever you are complete, erase yourself.<br>
> Whenever you are absent, complete yourself.

This is the main Watchy sketch for [NOW #06 — Re-Entry](../README.md). Every minute, the lower stroke alternates between completing the mark and disappearing. As the minute approaches the hour position, the stem withdraws upward toward the canopy. At coincidence (for example 04:20), the entire mark disappears into a negative corner cut inside the 25×25 square. The firmware draws only the current 1-bit frame; any afterimage belongs to the physical e-ink panel.

## Open in Arduino IDE

Open [Now_06.ino](Now_06.ino) with [ReturnStroke.h](ReturnStroke.h), `signature.h`, and the `monofonto*.h` headers in the same folder.

Build settings for Watchy v2.0:
- **Board:** Watchy v2.0
- **Partition Scheme:** Minimal SPIFFS
- **Upload Speed:** 921600
- **Erase All Flash Before Sketch Upload:** Disabled

Verified build with `esp32:esp32` **2.0.17**, `Watchy` **1.4.9**, and `GxEPD2` **1.5.7** (92% program storage, 19% dynamic memory; `Rtc_Pcf8563` 1.0.3 emits the usual AVR-architecture warning). Check the board revision on your watch before uploading. The stock menu is available for setting the time; manual NTP sync defaults to UTC+8 (`pool.ntp.org`), matching the other NOW sketches.

## Read the Face

No rail line or division ticks are drawn in firmware. The mark moves across the horizontal axis from `x = 16` (12 o'clock / minute 0) to `x = 184` (minute 60), with one hour per 5-minute interval:

- **Hour:** Follow the upper corner straight down along the horizontal axis. At 12 o'clock, the canopy folds back from the right so the horizontal arm stays visible.
- **Minute:** The centre of the square (`y = 136`) gives the minute position. The square has a 3×3 inner cutout when the stroke is complete and opens to 9×9 when absent.
- **Coincidence:** When hour and minute meet, the single 25×25 square with a negative corner cutout gives both readings.

## Controls

| Button on the face | Result |
| --- | --- |
| **Up** | Toggle between the live art face and the digital info view (12-hour time, AM/PM, date, battery level, and `S#ID`). Auto-returns to the art face on the next minute tick. |
| **Back** | Return to the live art face with a full refresh. |
| **Menu** | Open the standard Watchy menu. |

## Customize Weights and Polarity

- **Polarity:** Defaults to white on black (`whiteOnBlack = true` in [Now_06.ino](Now_06.ino)), matching Aion's polarity. Set `whiteOnBlack` to `false` for black on white and rebuild.
- **Minute stroke weight:** The main mark is 11 pixels thick and the minute stroke defaults to 5 pixels (`minuteWidth = 5` in [ReturnStroke.h](ReturnStroke.h)). Try 3, 5, 7, or 9 pixels and rebuild.

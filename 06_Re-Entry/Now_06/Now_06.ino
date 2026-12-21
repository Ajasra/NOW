#include <Watchy.h>
#include "ReturnStroke.h"
#include "monofonto28pt7b.h"
#include "monofonto8pt7b.h"
#include "monofonto6pt7b.h"
#include "signature.h"

// True for white ink on the dark surface (Aion's polarity). Set false for black on white.
constexpr bool whiteOnBlack = true;
constexpr uint16_t ink = whiteOnBlack ? GxEPD_WHITE : GxEPD_BLACK;
constexpr uint16_t paper = whiteOnBlack ? GxEPD_BLACK : GxEPD_WHITE;

RTC_DATA_ATTR int face = 0;

class ReEntryWatch : public Watchy {
 public:
  using Watchy::Watchy;

  void drawWatchFace() override {
    if (face != 0 && esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_EXT0) {
      face = 0;
    }

    if (face == 0) {
      ReturnStroke::draw(display, currentTime.Hour, currentTime.Minute, ink, paper);
    } else {
      drawDigital();
    }
  }

  void handleButtonPress() override {
    const uint64_t buttons = esp_sleep_get_ext1_wakeup_status();
    if (guiState != WATCHFACE_STATE || (buttons & MENU_BTN_MASK)) {
      Watchy::handleButtonPress();
      return;
    }

    if (buttons & UP_BTN_MASK) {
      face = (face == 0) ? 1 : 0;
      RTC.read(currentTime);
      showWatchFace(true);
    } else if (buttons & BACK_BTN_MASK) {
      face = 0;
      RTC.read(currentTime);
      showWatchFace(false);
    }
  }

 private:
  int8_t getBatteryLevel() {
    const float vbat = getBatteryVoltage();
    if (vbat > 4.1f) return 3;
    if (vbat > 3.95f) return 2;
    if (vbat > 3.80f) return 1;
    return 0;
  }

  void drawDigital() {
    display.fillScreen(paper);
    display.setTextColor(ink);

    char buf[24];

    // Signature / Serial ID (unified with other NOW sketches)
    display.setFont(&monofonto6pt7b);
    display.setCursor(10, 20);
    snprintf(buf, sizeof(buf), "S#ID: %08X", generateSignature());
    display.print(buf);

    // Actual 12-hour time
    display.setFont(&monofonto28pt7b);
    const int displayHour = (currentTime.Hour % 12 == 0) ? 12 : (currentTime.Hour % 12);
    display.setCursor(65, 85);
    snprintf(buf, sizeof(buf), "%02d", displayHour);
    display.print(buf);

    display.setCursor(65, 135);
    snprintf(buf, sizeof(buf), "%02d", currentTime.Minute);
    display.print(buf);

    display.setFont(&monofonto8pt7b);
    display.setCursor(85, 160);
    display.print(currentTime.Hour < 12 ? "AM" : "PM");

    // Date & Battery indicator
    display.setFont(&monofonto6pt7b);
    display.setCursor(10, 190);
    snprintf(buf, sizeof(buf), "%02d.%02d.%04d", currentTime.Day, currentTime.Month,
             tmYearToCalendar(currentTime.Year));
    display.print(buf);

    const int8_t batt = getBatteryLevel();
    display.setCursor(160, 190);
    if (batt <= 0) display.print("---");
    else if (batt == 1) display.print("--0");
    else if (batt == 2) display.print("-00");
    else display.print("000");
  }
};

watchySettings settings{};
ReEntryWatch watchy(settings);

void setup() {
  watchy.settings.ntpServer = "pool.ntp.org";
  watchy.settings.gmtOffset = 8 * 3600;  // Match the NOW project's UTC+8 NTP setting.
  watchy.init();
}

void loop() {}

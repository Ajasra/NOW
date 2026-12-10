#ifndef WATCHY_NOW_H
#define WATCHY_NOW_H

#include <Watchy.h>
#include <Timelib.h>
#include "monofonto28pt7b.h"
#include "monofonto10pt7b.h"
#include "monofonto8pt7b.h"
#include "monofonto6pt7b.h"
#include "signature.h"

RTC_DATA_ATTR int face = 0;
RTC_DATA_ATTR int cur_face = 0;

class WatchyNow : public Watchy {
    using Watchy::Watchy;
    public:
        void drawWatchFace();
        void drawFaceNow(int light, int batt, int face, int cur_face, int count, float movement);
        void handleButtonPress();
    private:
        int8_t getBatteryLevel();
};

#include "FaceNow.h"

void WatchyNow::handleButtonPress() {
    uint64_t wakeupBit = esp_sleep_get_ext1_wakeup_status();

    if (guiState == WATCHFACE_STATE) {
        if (wakeupBit & (UP_BTN_MASK | DOWN_BTN_MASK)) {
            face = (face == 0) ? 1 : 0;
            RTC.read(currentTime);
            showWatchFace(true); // Partial refresh
            return;
        }
        if (wakeupBit & BACK_BTN_MASK) {
            if (face != 0) {
                face = 0;
                RTC.read(currentTime);
                showWatchFace(true);
                return;
            }
        }
        if (wakeupBit & MENU_BTN_MASK) {
            Watchy::handleButtonPress();
            return;
        }
    } else {
        Watchy::handleButtonPress();
    }
}

void WatchyNow::drawWatchFace() {
    int8_t batteryLevel = getBatteryLevel();
    drawFaceNow(1, batteryLevel, face, cur_face, 0, 0.0f);
}

int8_t WatchyNow::getBatteryLevel() {
    int8_t batteryLevel = 0;
    float VBAT = getBatteryVoltage();
    if (VBAT > 4.1f) {
        batteryLevel = 3;
    } else if (VBAT > 3.95f) {
        batteryLevel = 2;
    } else if (VBAT > 3.80f) {
        batteryLevel = 1;
    } else {
        batteryLevel = 0;
    }
    return batteryLevel;
}

#endif

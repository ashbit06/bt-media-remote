/**
 * @file test_bt_media_remote.cpp
 * unit tests for the parts of bt-media-remote.ino that don't need the remote. 
 * everything else (buttons, led, bluetooth) is tested by hand on the remote.
 */

#include <cstdio>
#include "stubs/Arduino.h"
#include "../bt-media-remote.ino"

int failed = 0;

void check(bool passed, const char* name) {
    std::printf("%s %s\n", passed ? "PASS" : "FAIL", name);
    if (!passed) failed++;
}

int main() {
    uint32_t pressedAt = 0;
    uint32_t held = 0;

    updateButtonHeld(1, 0, 1000, pressedAt, held);
    check(pressedAt == 1000 && held == 0, "updateButtonHeld: press starts timer");
    updateButtonHeld(1, 1, 1750, pressedAt, held);
    check(held == 750, "updateButtonHeld: holding counts the time");
    updateButtonHeld(0, 1, 1800, pressedAt, held);
    check(pressedAt == 0 && held == 0, "updateButtonHeld: letting go resets");

    check(setButtonPref("button02", 233) > 0 && button2[0] ==233,
        "setButtonPref: changes a media key");
    check(setButtonPref("button15", 40) > 0 && button5[1] == 40,
        "setButtonPref: changes a keyboard key");
    check(setButtonPref("volume", 5) == -1, "setButtonPref: rejects a bad name");

    std::printf("%d failed\n", failed);
    return failed;
}


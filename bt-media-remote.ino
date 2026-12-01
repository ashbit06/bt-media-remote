// Copyright 2026 group 4

/**
 * @file bt-media-remote.ino
 * bluetooth media remote for the arduino nano esp32.
 *
 * pretends to be a bluetooth keyboard and sends media keys.
 *
 * hold a button to keep repeating it, hold play + volume up for 5 seconds to
 * go into pairing mode.
 *
 * led colors:
 * - green = starting up
 * - blinking blue = looking for a device
 * - white = connected to bluetooth
 * - yellow = connected to web app
 */

#include <HijelHID_BLEKeyboard.h>
#include <Preferences.h>
#include <string.h>
#include <cstdio>

/** bluetooth keyboard with its name, manufacturer, and battery level. */
HijelHID_BLEKeyboard keyboard("bt-remote", "group 4", 100);

/** preferences, storing the button configs*/
Preferences prefs;

/** pin numbers, buttons read HIGH when pressed. */
enum {
  PLAY_PAUSE = 2,
  SKIP_FORWARD = 3,
  SKIP_BACKWARD = 4,
  VOLUME_UP = 5,
  VOLUME_DOWN = 6,
  MODE_SWITCH = 7,
  BAT = A0,
  LED_R = A1,
  LED_G = A2,
  LED_B = A3
};

/** extra variable for detecting the moment when we are connected. */
int connected = 0;

/** current state of the mode switch */
int modeSwitch = 0;

/**
 * @name button mappings for profile 1
 * 
 * @{
 */
uint16_t button1[2], button2[2], button3[2], button4[2], button5[2];
/** @} */

/**
 * @name current button states
 *
 * keep track of what buttons are currently held.
 * @{
 */
int playPauseButton, skipForwardButton, skipBackwardButton, volumeUpButton,
    volumeDownButton = 0;
/** @} */

/**
 * @name previous button states
 *
 * keep track of what buttons were pressed in the previous loop.
 * @{
 */
int playPauseButtonLast, skipForwardButtonLast, skipBackwardButtonLast,
    volumeUpButtonLast, volumeDownButtonLast = 0;
/** @} */

/**
 * @name held times
 *
 * how long each button has been held in milliseconds.
 * @{
 */
uint32_t playPauseButtonHeld, skipForwardButtonHeld, skipBackwardButtonHeld,
    volumeUpButtonHeld, volumeDownButtonHeld = 0;
/** @} */

/**
 * @name press times
 *
 * when each button was pressed.
 * @{
 */
uint32_t playPauseButtonPressedAt, skipForwardButtonPressedAt,
    skipBackwardButtonPressedAt, volumeUpButtonPressedAt,
    volumeDownButtonPressedAt = 0;
/** @} */

/** set the led color. */
void writeRGB(bool r, bool g, bool b) {
  analogWrite(LEDR, r);
  analogWrite(LEDG, g);
  analogWrite(LEDB, b);
}

/**
 * work out how long a button has been held.
 *
 * - button -- is the button pressed right now
 * - buttonLast -- was it pressed last loop
 * - now -- current time in milliseconds
 * - pressedAt -- when the press started, gets updated
 * - held -- how long it has been held, 0 on the first press
 */
void updateButtonHeld(int button, int buttonLast, uint32_t now,
                      uint32_t& pressedAt, uint32_t& held) {
  if (button) {
    if (!buttonLast) pressedAt = now;
    held = now - pressedAt;
  } else {
    pressedAt = 0;
    held = 0;
  }
}

int setButtonPref(String name, uint16_t keyCode) {
  if (!name.startsWith("button")) return -1;

  int ret = prefs.putInt(name.c_str(), keyCode);
  int a = name.substring(7, 7).toInt();
  int b = name.substring(6, 6).toInt();

  switch (a) {
    case 1: button1[b] = keyCode; break;
    case 2: button2[b] = keyCode; break;
    case 3: button3[b] = keyCode; break;
    case 4: button4[b] = keyCode; break;
    case 5: button5[b] = keyCode; break;
  }
}

/** start serial, the pins, and bluetooth. */
void setup() {
  // initialize serial, disable when not connected to usb
  // otherwise it gets stuck here
  Serial.begin(115200);

  // initialize preferences
  prefs.begin("bt-remote");

  button1[0] = static_cast<uint16_t>(prefs.getInt("button01", MEDIA_PLAY_PAUSE));
  button2[0] = static_cast<uint16_t>(prefs.getInt("button02", MEDIA_NEXT_TRACK));
  button3[0] = static_cast<uint16_t>(prefs.getInt("button03", MEDIA_PREV_TRACK));
  button4[0] = static_cast<uint16_t>(prefs.getInt("button04", MEDIA_VOLUME_UP));
  button5[0] = static_cast<uint16_t>(prefs.getInt("button05", MEDIA_VOLUME_DOWN));
  button1[1] = static_cast<uint16_t>(prefs.getInt("button11", KEY_RETURN));
  button2[1] = static_cast<uint16_t>(prefs.getInt("button12", KEY_RIGHT));
  button3[1] = static_cast<uint16_t>(prefs.getInt("button13", KEY_LEFT));
  button4[1] = static_cast<uint16_t>(prefs.getInt("button14", KEY_UP));
  button5[1] = static_cast<uint16_t>(prefs.getInt("button15", KEY_DOWN));

  Serial.println("prefs ready");

  // initialize pins
  pinMode(PLAY_PAUSE, INPUT_PULLDOWN);
  pinMode(SKIP_FORWARD, INPUT_PULLDOWN);
  pinMode(SKIP_BACKWARD, INPUT_PULLDOWN);
  pinMode(VOLUME_UP, INPUT_PULLDOWN);
  pinMode(VOLUME_DOWN, INPUT_PULLDOWN);
  pinMode(MODE_SWITCH, INPUT_PULLDOWN);
  pinMode(BAT, INPUT);

  pinMode(LED_R, OUTPUT);
  pinMode(LED_G, OUTPUT);
  pinMode(LED_B, OUTPUT);

  // initialize bluetooth keyboard
  keyboard.setTapDelay(50);
  keyboard.setKeyGap(50);
  keyboard.begin();
  Serial.println("bluetooth ready");
  writeRGB(LOW, HIGH, LOW);
  delay(5000);
}

/** read the buttons and send keys, or look for a device. */
void loop() {
  playPauseButton = digitalRead(PLAY_PAUSE);
  skipForwardButton = digitalRead(SKIP_FORWARD);
  skipBackwardButton = digitalRead(SKIP_BACKWARD);
  volumeUpButton = digitalRead(VOLUME_UP);
  volumeDownButton = digitalRead(VOLUME_DOWN);
  modeSwitch = digitalRead(MODE_SWITCH);

  // update how long each button has been held
  uint32_t now = millis();
  updateButtonHeld(playPauseButton, playPauseButtonLast, now,
                   playPauseButtonPressedAt, playPauseButtonHeld);
  updateButtonHeld(skipForwardButton, skipForwardButtonLast, now,
                   skipForwardButtonPressedAt, skipForwardButtonHeld);
  updateButtonHeld(skipBackwardButton, skipBackwardButtonLast, now,
                   skipBackwardButtonPressedAt, skipBackwardButtonHeld);
  updateButtonHeld(volumeUpButton, volumeUpButtonLast, now,
                   volumeUpButtonPressedAt, volumeUpButtonHeld);
  updateButtonHeld(volumeDownButton, volumeDownButtonLast, now,
                   volumeDownButtonPressedAt, volumeDownButtonHeld);


  if (Serial.available()) {
    writeRGB(255, 255, 0);

    String command = Serial.readStringUntil('\n');
    command.trim();

    if (command == "GET") {
      Serial.printf("button1=%d,%d\n", prefs.getInt("button01", MEDIA_PLAY_PAUSE), prefs.getInt("button11", KEY_RETURN));
      Serial.printf("button2=%d,%d\n", prefs.getInt("button02", MEDIA_NEXT_TRACK), prefs.getInt("button12", KEY_RIGHT));
      Serial.printf("button3=%d,%d\n", prefs.getInt("button03", MEDIA_PREV_TRACK), prefs.getInt("button13", KEY_LEFT));
      Serial.printf("button4=%d,%d\n", prefs.getInt("button04", MEDIA_VOLUME_UP), prefs.getInt("button14", KEY_UP));
      Serial.printf("button5=%d,%d\n", prefs.getInt("button05", MEDIA_VOLUME_DOWN), prefs.getInt("button15", KEY_DOWN));
      Serial.println("OK");
    } else if (command.startsWith("SET ")) {
      int sep = command.indexOf(' ', 4);
      if (sep != -1) {
        String name = command.substring(4, sep);
        uint16_t value = static_cast<uint16_t>(command.substring(sep+1).toInt());
        setButtonPref(name, value);
      }
    }
    else Serial.println("ERROR unknown command");
  } else if (keyboard.isConnected()) {
    // just connected
    if (!connected) {
      Serial.println("connected to device");
      for (int i = 0; i < 4; i++) {
        // blink 4 times in 1 second
        writeRGB(LOW, LOW, HIGH);
        delay(125);
        writeRGB(LOW, LOW, LOW);
        delay(125);
      }
      writeRGB(HIGH, HIGH, HIGH);
      connected = 1;
      delay(500);
    }

    // print button states for debugging
    char buffer[10];
    snprintf(buffer, sizeof(buffer), "%d %d %d %d %d", playPauseButton,
             skipBackwardButton, skipForwardButton, volumeUpButton,
             volumeDownButton);
    Serial.println("P < > + -");
    Serial.println(buffer);

    // pairing -- only play & volume up buttons pressed for 5 seconds
    // everything else -- tap once, if held longer than 750ms keep tapping
    if (playPauseButton && volumeUpButton && playPauseButtonHeld > 5000 &&
        volumeUpButtonHeld > 5000 &&
        !(skipForwardButton || skipBackwardButton || volumeDownButton)) {
      Serial.println("start pairing mode");
      keyboard.clearBonds();
    } else if (playPauseButton) {  // play/pause
      if (playPauseButtonHeld == 0)
        keyboard.tap(button1[modeSwitch]);
      else if (playPauseButtonHeld > 1000)
        keyboard.tap(button1[modeSwitch], 0, 500);
    } else if (skipForwardButton) {  // skip forward
      if (skipForwardButtonHeld == 0)
        keyboard.tap(button2[modeSwitch]);
      else if (skipForwardButtonHeld > 1000)
        keyboard.tap(button2[modeSwitch], 0, 500);
    } else if (skipBackwardButton) {  // skip backward
      if (skipBackwardButtonHeld == 0)
        keyboard.tap(button3[modeSwitch]);
      else if (skipBackwardButtonHeld > 1000)
        keyboard.tap(button3[modeSwitch], 0, 500);
    } else if (volumeUpButton) {  // volume up
      if (volumeUpButtonHeld == 0)
        keyboard.tap(button4[modeSwitch]);
      else if (volumeUpButtonHeld > 250)
        keyboard.tap(button4[modeSwitch], 0, 200);
    } else if (volumeDownButton) {  // volume down
      if (volumeDownButtonHeld == 0)
        keyboard.tap(button5[modeSwitch]);
      else if (volumeDownButtonHeld > 250)
        keyboard.tap(button5[modeSwitch], 0, 200);
    }

    // update battery level every 5 seconds
    if (now % 5000 == 0) {
      keyboard.setBatteryLevel(analogRead(BAT));
      // TODO(ashbit06): use an actual battery percentage calculation
    }
  } else {
    // just disconnected
    if (connected) {
      Serial.println("disconnected from device");
      connected = 0;
    }

    Serial.println("searching for bluetooth device...");

    // blink blue for every second that there is no device
    writeRGB(LOW, LOW, HIGH);
    delay(500);
    writeRGB(LOW, LOW, LOW);
    delay(500);
  }

  // remember button states for the next loop
  playPauseButtonLast = playPauseButton;
  skipForwardButtonLast = skipForwardButton;
  skipBackwardButtonLast = skipBackwardButton;
  volumeUpButtonLast = volumeUpButton;
  volumeDownButtonLast = volumeDownButton;

  keyboard.releaseAll();
}

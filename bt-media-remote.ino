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
HijelHID_BLEKeyboard keyboard("bt-remote", "group 4");

/** preferences, storing the button configs*/
Preferences prefs;

/** pin numbers, buttons read HIGH when pressed. */
enum {
  PLAY_PAUSE = 2,
  SKIP_FORWARD = 3,
  SKIP_BACKWARD = 4,
  VOLUME_UP = 5,
  VOLUME_DOWN = 6,
  LED_R = LED_RED,
  LED_G = LED_GREEN,
  LED_B = LED_BLUE
};

/** extra variable for detecting the moment when we are connected. */
int connected = 0;

/** current mode */
int mode = 0;

/** tracks when the mode was switched */

/**
 * @name button mappings
 * 
 * stored as {media profile, keyboard profile}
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
int button1State, button2State, button3State, button4State, button5State = 0;
/** @} */

/**
 * @name previous button states
 *
 * keep track of what buttons were pressed in the previous loop.
 * @{
 */
int button1LastState, button2LastState, button3LastState, button4LastState, button5LastState = 0;
/** @} */

/**
 * @name held times
 *
 * how long each button has been held in milliseconds.
 * @{
 */
uint32_t button1Held, button2Held, button3Held, button4Held, button5Held = 0;
/** @} */

/**
 * @name press times
 *
 * when each button was pressed.
 * @{
 */
uint32_t button1PressedAt, button2PressedAt, button3PressedAt, button4PressedAt, button5PressedAt = 0;
/** @} */

/** set the led color. */
void writeRGB(bool r, bool g, bool b) {
  digitalWrite(LEDR, !r);
  digitalWrite(LEDG, !g);
  digitalWrite(LEDB, !b);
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

/**
 * write a new button pref to the internal storage
 * 
 * - name -- name of the button (ex. "button01")
 * - keyCode -- keycode of the new key
 */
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
    default: ret = -1;
  }

  return ret;
}

/**
 * taps the button based on the type of key
 * 
 * type -- media key (u16) or regular key (u8)
 * 
 * the rest of the parameters follow that of keyboard.tap()
 */
void tapMappedButton(uint16_t keyCode, int profile, uint16_t delayMs = 0,
                     uint16_t keyGap = 0) {
    Serial.printf("[send] mode=%d key=0x%04X (%u)\n", profile, keyCode, keyCode);

    // print button states for debugging
    char buffer[32];
    snprintf(buffer, sizeof(buffer), "%d %d %d %d %d    mode %d",
             button1State, button3State, button2State, button4State,
             button5State, mode);
    //              1 2 3 4 5
    Serial.println("P < > + -");
    Serial.println(buffer);

  if (profile == 0) {
    keyboard.tap(keyCode, delayMs, keyGap);
  } else {
    keyboard.tap(static_cast<uint8_t>(keyCode), 0, delayMs, keyGap);
  }
}

/** start serial, the pins, and bluetooth. */
void setup() {
  // initialize serial, disable when not connected to usb
  // otherwise it gets stuck here
  Serial.begin(115200);
  // while (!Serial) {}
  delay(100);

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

  Serial.printf("1: %c, %c --- %d, %d\n", 'P', 'E', button1[0], button1[1]);
  Serial.printf("2: %c, %c --- %d, %d\n", '<', '<', button2[0], button2[1]);
  Serial.printf("3: %c, %c --- %d, %d\n", '>', '>', button3[0], button3[1]);
  Serial.printf("4: %c, %c --- %d, %d\n", '+', '^', button4[0], button4[1]);
  Serial.printf("5: %c, %c --- %d, %d\n", '-', 'v', button5[0], button5[1]);

  Serial.println("prefs ready");

  // initialize pins
  pinMode(PLAY_PAUSE, INPUT_PULLDOWN);
  pinMode(SKIP_FORWARD, INPUT_PULLDOWN);
  pinMode(SKIP_BACKWARD, INPUT_PULLDOWN);
  pinMode(VOLUME_UP, INPUT_PULLDOWN);
  pinMode(VOLUME_DOWN, INPUT_PULLDOWN);

  pinMode(LED_R, OUTPUT);
  pinMode(LED_G, OUTPUT);
  pinMode(LED_B, OUTPUT);

  // initialize bluetooth keyboard
  keyboard.setTapDelay(0);
  keyboard.setKeyGap(250);
  keyboard.begin();
  keyboard.setLogLevel(HIDLogLevel::Verbose);
  Serial.println("bluetooth ready");
  writeRGB(LOW, HIGH, LOW);
  delay(2000);
}

/** read the buttons and send keys, or look for a device. */
void loop() {
  uint32_t now = millis();

  button1State = digitalRead(PLAY_PAUSE);
  button2State = digitalRead(SKIP_FORWARD);
  button3State = digitalRead(SKIP_BACKWARD);
  button4State = digitalRead(VOLUME_UP);
  button5State = digitalRead(VOLUME_DOWN);

  // update how long each button has been held
  updateButtonHeld(button1State, button1LastState, now,
                   button1PressedAt, button1Held);
  updateButtonHeld(button2State, button2LastState, now,
                   button2PressedAt, button2Held);
  updateButtonHeld(button3State, button3LastState, now,
                   button3PressedAt, button3Held);
  updateButtonHeld(button4State, button4LastState, now,
                   button4PressedAt, button4Held);
  updateButtonHeld(button5State, button5LastState, now,
                   button5PressedAt, button5Held);


  if (Serial.available()) {
    writeRGB(HIGH, HIGH, LOW);

    String command = Serial.readStringUntil('\n');
    command.trim();

    if (command == "GET") {  // print current button settings
      Serial.printf("button1=%d,%d\n", prefs.getInt("button01", MEDIA_PLAY_PAUSE), prefs.getInt("button11", KEY_RETURN));
      Serial.printf("button2=%d,%d\n", prefs.getInt("button02", MEDIA_NEXT_TRACK), prefs.getInt("button12", KEY_RIGHT));
      Serial.printf("button3=%d,%d\n", prefs.getInt("button03", MEDIA_PREV_TRACK), prefs.getInt("button13", KEY_LEFT));
      Serial.printf("button4=%d,%d\n", prefs.getInt("button04", MEDIA_VOLUME_UP), prefs.getInt("button14", KEY_UP));
      Serial.printf("button5=%d,%d\n", prefs.getInt("button05", MEDIA_VOLUME_DOWN), prefs.getInt("button15", KEY_DOWN));
      Serial.println("OK");
    } else if (command.startsWith("SET ")) {  // set a button to a key
      int sep = command.indexOf(' ', 4);
      if (sep != -1) {
        String name = command.substring(4, sep);
        uint16_t value = static_cast<uint16_t>(command.substring(sep+1).toInt());
        if (setButtonPref(name, value) > 0) Serial.printf("set key %s to %d\n", name, value);
        else Serial.println("invalid arguments");
      }
    }
    else Serial.println("ERROR unknown command");
    delay(2000);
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
      connected = 1;
      delay(500);
    }

    writeRGB(HIGH, HIGH, HIGH);

    // pairing -- only play & volume up buttons pressed for 5 seconds
    // everything else -- tap once, if held longer than 750ms keep tapping
    if (button1State && button4State && button1Held > 5000 &&
        button4Held > 5000 &&
        !(button2State || button3State || button5State)) {
      Serial.println("start pairing mode");
      keyboard.clearBonds();
    } else if (button1State && button5State && !(button1LastState && button5LastState)) {  // mode switch
      mode = !mode;
      keyboard.setKeyGap(mode ? 250 : 50);

      Serial.printf("switched mode to %d\n", mode);
      for (int i = 0; i < 4; i++) {
        writeRGB(LOW, HIGH, LOW);
        delay(125);
        writeRGB(LOW, LOW, LOW);
        delay(125);
      }
    } else if (button1State) {  // play/pause
      if (button1Held == 0)
        tapMappedButton(button1[mode], mode);
      else if (button1Held > 1000)
        tapMappedButton(button1[mode], mode, 0, mode ? 100 : 500);
    } else if (button2State) {  // skip forward
      if (button2Held == 0)
        tapMappedButton(button2[mode], mode);
      else if (button2Held > 1000)
        tapMappedButton(button2[mode], mode, 0, mode ? 100 : 1000);
    } else if (button3State) {  // skip backward
      if (button3Held == 0)
        tapMappedButton(button3[mode], mode);
      else if (button3Held > 1000)
        tapMappedButton(button3[mode], mode, 0, mode ? 100 : 1000);
    } else if (button4State) {  // volume up
      if (button4Held == 0)
        tapMappedButton(button4[mode], mode);
      else if (button4Held > 250)
        tapMappedButton(button4[mode], mode, 0, mode ? 100 : 200);
    } else if (button5State) {  // volume down
      if (button5Held == 0)
        tapMappedButton(button5[mode], mode);
      else if (button5Held > 250)
        tapMappedButton(button5[mode], mode, 0, mode ? 100 : 200);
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
  button1LastState = button1State;
  button2LastState = button2State;
  button3LastState = button3State;
  button4LastState = button4State;
  button5LastState = button5State;

  // keyboard.releaseAll();
}

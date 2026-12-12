/**
 * @file HijelHID_BLEKeyboard.h
 * stand-in for the bluetooth keyboard library, so unit testing can be done on the pc
 * keycodes match the real library
 */

#ifndef TESTS_STUBS_HIJELHID_BLEKEYBOARD_H_
#define TESTS_STUBS_HIJELHID_BLEKEYBOARD_H_

#include <cstdint>

#define MEDIA_NEXT_TRACK static_cast<uint16_t>(0x00B5)
#define MEDIA_PREV_TRACK static_cast<uint16_t>(0x00B6)
#define MEDIA_PLAY_PAUSE static_cast<uint16_t>(0x00CD)
#define MEDIA_VOLUME_UP static_cast<uint16_t>(0x00E9)
#define MEDIA_VOLUME_DOWN static_cast<uint16_t>(0x00EA)
#define KEY_RETURN static_cast<uint8_t>(0x28)
#define KEY_RIGHT static_cast<uint8_t>(0x4F)
#define KEY_LEFT static_cast<uint8_t>(0x50)
#define KEY_DOWN static_cast<uint8_t>(0x51)
#define KEY_UP static_cast<uint8_t>(0x52)

enum class HIDLogLevel { Off, Normal, Verbose };

/** stand-in for the bluetooth keyboard. */
class HijelHID_BLEKeyboard {
 public:
  HijelHID_BLEKeyboard(const char* name, const char* maker) {}
  void setTapDelay(uint16_t ms) {}
  void setKeyGap(uint16_t ms) {}
  void begin() {}
  void setLogLevel(HIDLogLevel level) {}
  bool isConnected() { return false; }
  void clearBonds() {}
  void tap(uint8_t key, uint8_t mods, uint16_t delayMs, uint16_t gap) {}
  void tap(uint16_t key, uint16_t delayMs = 0, uint16_t gap = 0) {}
};

#endif  // TESTS_STUBS_HIJELHID_BLEKEYBOARD_H_
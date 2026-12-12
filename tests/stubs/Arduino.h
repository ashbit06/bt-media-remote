/**
 * @file Arduino.h
 * stand-in for the arduino core, so the sketch can be unit tested on a pc.
 * it only has what bt-media-remote.ino needs to compile.
 */

#ifndef TESTS_STUBS_ARDUINO_H_
#define TESTS_STUBS_ARDUINO_H_

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>

#define HIGH 1
#define LOW 0
#define OUTPUT 0x03
#define INPUT_PULLDOWN 0x09
#define LED_RED 46
#define LED_GREEN 45
#define LED_BLUE 47
#define LEDR LED_RED
#define LEDG LED_GREEN
#define LEDB LED_BLUE

/** the parts of arduino's String that the sketch uses. */
class String {
 public:
  String(const char* text = "") : text_(text) {}  // NOLINT(runtime/explicit)
  explicit String(const std::string& text) : text_(text) {}

  const char* c_str() const { return text_.c_str(); }

  bool startsWith(const String& start) const {
    return text_.rfind(start.text_, 0) == 0;
  }

  /** same as arduino: characters from left up to, not including, right. */
  String substring(size_t left, size_t right) const {
    if (left >= text_.size()) return String();
    return String(text_.substr(left, right - left));
  }
  String substring(size_t left) const { return substring(left, text_.size()); }

  /** same as arduino: the number at the start, or 0 if there isn't one. */
  int32_t toInt() const {
    return static_cast<int32_t>(std::strtol(text_.c_str(), nullptr, 10));
  }

  int indexOf(char c, size_t from) const {
    size_t found = text_.find(c, from);
    return found == std::string::npos ? -1 : static_cast<int>(found);
  }
  void trim() {}
  bool operator==(const char* other) const { return text_ == other; }

 private:
  std::string text_;
};

/** stand-in for the usb serial port. */
struct FakeSerial {
  void begin(int baud) {}
  int available() { return 0; }
  String readStringUntil(char end) { return String(); }
  void println(const char* text) {}
  template <typename... Args>
  void printf(const char* format, Args... args) {}
};
inline FakeSerial Serial;

inline uint32_t millis() { return 0; }
inline void delay(uint32_t ms) {}
inline void pinMode(uint8_t pin, uint8_t mode) {}
inline int digitalRead(uint8_t pin) { return LOW; }
inline void digitalWrite(uint8_t pin, uint8_t value) {}

#endif  // TESTS_STUBS_ARDUINO_H_
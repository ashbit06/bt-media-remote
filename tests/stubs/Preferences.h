/**
 * @file Preferences.h
 * stand-in for the esp32 Preferences library so unit testing can happen on a pc
 */

#ifndef TESTS_STUBS_PREFERENCES_H_
#define TESTS_STUBS_PREFERENCES_H_

#include <cstdint>
#include <map>
#include <string>

/** stand-in for the board's saved settings */
class Preferences {
    public:
    void begin(const char* name) {}
    int32_t getInt(const char* key, int32_t value) {
        return saved.count(key) ? saved[key] : value;
    }
    size_t putInt(const char* key, int32_t value) {
        saved[key] = value;
        return sizeof(value);
    }

    private:
    std::map<std::string, int32_t> saved;
};

#endif
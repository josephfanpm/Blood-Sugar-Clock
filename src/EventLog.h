#ifndef EVENTLOG_H
#define EVENTLOG_H

#include <Arduino.h>

#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

// Short, persistent record of what happened to the clock: restarts and why, Wi-Fi connects and drops,
// setup mode, and data source trouble. Unlike the debug LogBuffer, it is kept in every build and is
// stored on LittleFS, so it survives restarts and explains them afterwards. Served by GET /api/logs.
//
// Only events are written, never routine debug output, to keep flash wear low. The log rolls over
// between two files, so it never takes more than 2 * MAX_FILE_BYTES of flash.
class EventLog {
public:
    // Call once LittleFS is mounted. Records the start-up and the reason for the last restart.
    static void begin();
    static void add(const String& message);
    // Records why the clock is about to restart, then restarts it.
    static void restart(const String& reason);

    static constexpr const char* CURRENT_PATH = "/events.log";
    static constexpr const char* PREVIOUS_PATH = "/events.old.log";

    // Plain-language name for an ESP32 Wi-Fi disconnect reason code.
    static String wifiReasonText(uint8_t reason);

private:
    static constexpr size_t MAX_FILE_BYTES = 16 * 1024;
    static SemaphoreHandle_t mutex;
    static String resetReasonText();
    static String timestamp();
};

#endif  // EVENTLOG_H

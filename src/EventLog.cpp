#include "EventLog.h"

#include <LittleFS.h>
#include <esp_system.h>
#include <esp_wifi_types.h>
#include <time.h>

#include "globals.h"

SemaphoreHandle_t EventLog::mutex = nullptr;

void EventLog::begin() {
    if (mutex == nullptr) {
        mutex = xSemaphoreCreateMutex();
    }
    add("---- Started, firmware " + String(VERSION) + ". Last restart: " + resetReasonText());
}

void EventLog::add(const String& message) {
    String line = timestamp() + "  " + message + "\n";
    Serial.print("[event] " + line);
#ifdef DEBUG
    LogBuffer::append("[event] " + line);
#endif

    if (mutex == nullptr || xSemaphoreTake(mutex, pdMS_TO_TICKS(1000)) != pdTRUE) {
        return;
    }

    if (LittleFS.exists(CURRENT_PATH)) {
        File current = LittleFS.open(CURRENT_PATH, "r");
        size_t size = current ? current.size() : 0;
        if (current) {
            current.close();
        }
        if (size + line.length() > MAX_FILE_BYTES) {
            LittleFS.remove(PREVIOUS_PATH);
            LittleFS.rename(CURRENT_PATH, PREVIOUS_PATH);
        }
    }

    File file = LittleFS.open(CURRENT_PATH, "a");
    if (file) {
        file.print(line);
        file.close();
    }

    xSemaphoreGive(mutex);
}

void EventLog::restart(const String& reason) {
    add("Restarting: " + reason);
    delay(100);
    LittleFS.end();
    ESP.restart();
}

// Local time once the clock has synced it, plus time since start-up, which is always known and
// lets lines written before the first sync be placed relative to each other.
String EventLog::timestamp() {
    char when[24] = "time not set       ";
    time_t now;
    time(&now);
    struct tm timeinfo;
    localtime_r(&now, &timeinfo);
    if (timeinfo.tm_year > (2016 - 1900)) {
        strftime(when, sizeof(when), "%Y-%m-%d %H:%M:%S", &timeinfo);
    }

    unsigned long seconds = millis() / 1000;
    unsigned long days = seconds / 86400;
    char uptime[24];
    snprintf(
        uptime, sizeof(uptime), "up %lud %02lu:%02lu:%02lu", days, (seconds / 3600) % 24,
        (seconds / 60) % 60, seconds % 60);

    return String(when) + "  " + uptime;
}

String EventLog::resetReasonText() {
    switch (esp_reset_reason()) {
        case ESP_RST_POWERON:
            return "power on (plugged in, or power came back after an outage)";
        case ESP_RST_EXT:
            return "reset pin";
        case ESP_RST_SW:
            return "software restart (see the line before this one)";
        case ESP_RST_PANIC:
            return "crash (firmware error)";
        case ESP_RST_INT_WDT:
        case ESP_RST_TASK_WDT:
        case ESP_RST_WDT:
            return "watchdog (the firmware froze)";
        case ESP_RST_DEEPSLEEP:
            return "woke from deep sleep";
        case ESP_RST_BROWNOUT:
            return "brownout (power dipped; try a stronger USB charger or cable)";
        case ESP_RST_SDIO:
            return "SDIO reset";
        default:
            return "unknown";
    }
}

String EventLog::wifiReasonText(uint8_t reason) {
    String text;
    switch (reason) {
        case WIFI_REASON_NO_AP_FOUND:
            text = "network not found (router off, restarting, or out of range)";
            break;
        case WIFI_REASON_BEACON_TIMEOUT:
            text = "router stopped answering (weak signal or router restarted)";
            break;
        case WIFI_REASON_AUTH_FAIL:
        case WIFI_REASON_4WAY_HANDSHAKE_TIMEOUT:
        case WIFI_REASON_HANDSHAKE_TIMEOUT:
            text = "router rejected the sign-in (wrong password, or a weak signal)";
            break;
        case WIFI_REASON_ASSOC_LEAVE:
            text = "the clock disconnected on purpose";
            break;
        case WIFI_REASON_AUTH_EXPIRE:
        case WIFI_REASON_ASSOC_EXPIRE:
        case WIFI_REASON_AUTH_LEAVE:
            text = "router dropped the clock";
            break;
        case WIFI_REASON_ASSOC_FAIL:
        case WIFI_REASON_CONNECTION_FAIL:
            text = "connection failed";
            break;
        default:
            text = "other";
    }
    return text + " [code " + String(reason) + "]";
}

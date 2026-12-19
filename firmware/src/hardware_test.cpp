// USB-powered breadboard test. GPIO outputs are for resistor-limited LEDs only.
#include <Arduino.h>
#include <Wire.h>
#include <time.h>

#ifndef SENSOR_TEST
#include <WiFi.h>
#endif

namespace {
constexpr uint8_t rtc = 0x68;
bool busReady;
uint32_t lastReport;
constexpr int ldr = 34;
constexpr int pir = 27;

#ifdef SENSOR_TEST
constexpr uint32_t warmupMs = 60000;
uint32_t pirStart;
bool pirReady = false;
int previousPir = LOW;

#ifndef ACTIVE_BUZZER_DRIVER
int ldrRaw = -1, ldrStable = -1, coveredLevel = -1, darkLevel = -1;
uint32_t ldrChanged, ldrEdges;

const char *lightLabel() {
    if (ldrStable < 0 || ldrStable != ldrRaw) return "settling";
    if (darkLevel < 0) return "uncalibrated";
    return ldrStable == darkLevel ? "DARK" : "BRIGHT";
}

void checkLight(uint32_t now) {
    int level = digitalRead(ldr);
    if (level != ldrRaw) {
        if (ldrRaw >= 0) ++ldrEdges;
        ldrRaw = level;
        ldrChanged = now;
    }
    if (now - ldrChanged >= 30 && level != ldrStable) {
        ldrStable = level;
        Serial.printf("LDR GPIO34 D0=%d | %s\n", level, lightLabel());
    }
}

void calibrateLight(char key, uint32_t now) {
    if (now - ldrChanged < 30 || ldrStable != ldrRaw || ldrStable < 0) {
        Serial.println("Wait for a steady D0 and retry.");
    } else if (key == 'd') {
        coveredLevel = ldrStable;
        darkLevel = -1;
        Serial.printf("Covered D0=%d. Expose to bright light and send b.\n", coveredLevel);
    } else if (coveredLevel < 0) {
        Serial.println("Cover the LDR and send d first.");
    } else if (ldrStable == coveredLevel) {
        Serial.println("D0 unchanged. Adjust the LDR threshold and repeat d then b.");
    } else {
        darkLevel = coveredLevel;
        coveredLevel = -1;
        Serial.printf("LDR calibrated until reset | DARK=%d BRIGHT=%d\n", darkLevel, ldrStable);
    }
}
#endif

void checkMotion(uint32_t now) {
    int level = digitalRead(pir);
    if (!pirReady) {
        if (now - pirStart < warmupMs) return;
        pirReady = true;
        Serial.println("PIR warm-up complete. Wait for LOW, then walk across the sensor.");
    } else if (level != previousPir) {
        Serial.println(level ? "PIR rising edge | motion detected" : "PIR falling edge | output cleared");
    }
    previousPir = level;
}
#endif

struct Channel {
    const char *name;
    uint8_t button, led;
    bool raw = false, pressed = false, on = false;
    uint32_t changed = 0;
};
Channel channels[] = {{"Light", 18, 25}, {"Charger", 19, 26}, {"Kettle", 23, 33}};
#ifndef SENSOR_TEST
bool scanning;
#endif

// Only enable for a verified active-high driver input compatible with 3.3 V.
#ifdef ACTIVE_BUZZER_DRIVER
constexpr int buzzer = 32;
bool buzzing = false;
uint32_t beepStart;
#endif

void setLed(Channel &c, bool on) {
    c.on = on;
    digitalWrite(c.led, on ? HIGH : LOW);
    Serial.printf("%s LED GPIO %u commanded %s\n", c.name, c.led, on ? "ON" : "OFF");
}

void buttons(uint32_t now) {
    for (auto &c : channels) {
        bool down = digitalRead(c.button) == LOW;
        if (down != c.raw) {
            c.raw = down;
            c.changed = now;
        }
        if (down != c.pressed && now - c.changed >= 35) {
            c.pressed = down;
            Serial.printf("Button GPIO %u %s\n", c.button, down ? "pressed" : "released");
            if (down) setLed(c, !c.on);
        }
    }
}

// Select the first register for a burst read.
bool readRtc(uint8_t reg, uint8_t *data, size_t count) {
    if (!busReady) return false;
    Wire.beginTransmission(rtc);
    Wire.write(reg);
    if (Wire.endTransmission(false) != 0 || Wire.requestFrom(rtc, count) != count)
        return false;
    for (size_t i = 0; i < count; ++i) data[i] = Wire.read();
    return true;
}

int bcd(uint8_t value) {
    if ((value & 15) > 9 || (value >> 4) > 9) return -1;
    return (value >> 4) * 10 + (value & 15);
}

void printClock() {
    uint8_t d[7], status;
    if (!readRtc(0, d, sizeof d) || !readRtc(0x0f, &status, 1)) {
        Serial.println("RTC read failed at 0x68 | check power, SDA21, SCL22");
        return;
    }
    int sec = bcd(d[0]), min = bcd(d[1]), hour = bcd(d[2] & 0x3f);
    if (d[2] & 0x40) {
        int h = bcd(d[2] & 0x1f);
        hour = h < 1 || h > 12 ? -1 : h % 12 + ((d[2] & 0x20) ? 12 : 0);
    }
    int day = bcd(d[4]), month = bcd(d[5] & 0x1f), year = bcd(d[6]);
    if (sec < 0 || sec > 59 || min < 0 || min > 59 || hour < 0 || hour > 23 ||
        day < 1 || day > 31 || month < 1 || month > 12 || year < 0) {
        Serial.println("RTC responded but time fields are invalid");
        return;
    }
    Serial.printf("RTC=%04d-%02d-%02d %02d:%02d:%02d%s\n",
                  2000 + year + ((d[5] & 0x80) ? 100 : 0), month, day, hour, min, sec,
                  (status & 0x80) ? " | clock lost power or stopped; verify time" : "");
}

#ifdef SENSOR_TEST
uint8_t encode(int n) {
    return (n / 10) * 16 + n % 10;
}

// Only an explicit USB command sets the DS3231. Store Karachi local time.
bool syncClock(const String &command) {
    if (!busReady || !command.startsWith("SET ") || command.length() != 14) return false;
    for (int i = 4; i < 14; ++i)
        if (!isDigit(command[i])) return false;
    time_t local = strtoll(command.c_str() + 4, nullptr, 10) + 5 * 3600;
    tm t{};
    if (!gmtime_r(&local, &t) || t.tm_year < 124 || t.tm_year > 199) return false;
    uint8_t data[] = {encode(t.tm_sec), encode(t.tm_min), encode(t.tm_hour),
                      encode(t.tm_wday + 1), encode(t.tm_mday), encode(t.tm_mon + 1),
                      encode(t.tm_year - 100)};
    Wire.beginTransmission(rtc);
    Wire.write(uint8_t(0));
    Wire.write(data, sizeof data);
    if (Wire.endTransmission() != 0) return false;
    uint8_t check[7], status;
    if (!readRtc(0, check, sizeof check) || memcmp(data, check, sizeof data) != 0 ||
        !readRtc(0x0f, &status, 1)) return false;
    // Clear oscillator stop only. Writing ones to alarm flags preserves them.
    Wire.beginTransmission(rtc);
    Wire.write(uint8_t(0x0f));
    Wire.write(uint8_t((status & 0x08) | 0x03));
    return Wire.endTransmission() == 0 && readRtc(0x0f, &status, 1) && !(status & 0x80);
}
#else
void commands() {
    if (Serial.available()) {
        int key = Serial.read();
        if (key >= '1' && key <= '3') {
            auto &c = channels[key - '1'];
            setLed(c, !c.on);
        } else if (key == '0') {
            for (auto &c : channels) setLed(c, false);
        } else if ((key == 'w' || key == 'W') && !scanning) {
            WiFi.persistent(false);
            WiFi.mode(WIFI_STA);
            scanning = WiFi.scanNetworks(true) == WIFI_SCAN_RUNNING;
            Serial.println(scanning ? "Wi-Fi scanning..." : "Wi-Fi scan start failed");
            if (!scanning) WiFi.mode(WIFI_OFF);
        }
    }
    if (scanning) {
        int n = WiFi.scanComplete();
        if (n == WIFI_SCAN_RUNNING) return;
        if (n >= 0) Serial.printf("Wi-Fi scan complete: %d networks found\n", n);
        else Serial.println("Wi-Fi scan failed");
        WiFi.scanDelete();
        WiFi.mode(WIFI_OFF);
        scanning = false;
    }
}
#endif
}

void setup() {
    Serial.begin(115200);
    for (auto &c : channels) {
        pinMode(c.led, OUTPUT);
        digitalWrite(c.led, LOW);
        pinMode(c.button, INPUT_PULLUP);
        c.raw = c.pressed = digitalRead(c.button) == LOW;
    }
#ifdef ACTIVE_BUZZER_DRIVER
    pinMode(buzzer, OUTPUT);
    digitalWrite(buzzer, LOW);
    Serial.println("TMB12A05 driver GPIO32 | send b for a 150 ms beep");
#endif
    pinMode(pir, INPUT_PULLDOWN);
    pinMode(ldr, INPUT);  // GPIO34 has no internal pull-up.
    busReady = Wire.begin(21, 22, 100000);
    Wire.setTimeOut(25);
#ifdef SENSOR_TEST
    Serial.println("Buttons or Serial: 1 light, 2 charger, 3 kettle LED, 0 all off");
    pirStart = millis();
    Serial.println("DS3231 SDA21 SCL22 | LDR D0 GPIO34 | PIR OUT GPIO27");
#ifndef ACTIVE_BUZZER_DRIVER
    Serial.println("LDR calibration | d when covered, b in bright light");
#endif
#else
    Serial.println("\nHardware test | 1 light, 2 charger, 3 kettle LED, 0 all off, w Wi-Fi scan");
    Serial.println("Buzzer GPIO32 unused. Allow PIR about 60 seconds to settle.");
#endif
}

void loop() {
    uint32_t now = millis();
    buttons(now);
#ifdef SENSOR_TEST
    checkMotion(now);
#ifndef ACTIVE_BUZZER_DRIVER
    checkLight(now);
#endif
    // Keep SET timestamps separate from single-key LED tests.
    static String clockLine;
    while (Serial.available()) {
        char key = Serial.read();
        if (clockLine.length() || key == 'S') {
            if (key == '\n' || key == '\r') {
                Serial.println(syncClock(clockLine) ? "SYNC OK" : "SYNC FAILED");
                clockLine = "";
            } else if (clockLine.length() < 15) {
                clockLine += key;
            }
        } else if (key >= '1' && key <= '3') {
            auto &c = channels[key - '1'];
            setLed(c, !c.on);
        } else if (key == '0') {
            for (auto &c : channels) setLed(c, false);
#ifdef ACTIVE_BUZZER_DRIVER
        } else if (key == 'b') {
            if (!buzzing) {
                digitalWrite(buzzer, HIGH);
                beepStart = millis();
                buzzing = true;
                Serial.println("Buzzer pulse commanded");
            }
#else
        } else if (key == 'd' || key == 'b') {
            calibrateLight(key, now);
#endif
        }
    }
#ifdef ACTIVE_BUZZER_DRIVER
    if (buzzing && millis() - beepStart >= 150) {
        digitalWrite(buzzer, LOW);
        buzzing = false;
    }
#endif
#else
    commands();
#endif
    if (now - lastReport >= 1000) {
        lastReport = now;
#ifndef SENSOR_TEST
        Serial.printf("%lus | LDR D0=%d | PIR=%d | ", (unsigned long)(now / 1000),
                      digitalRead(ldr), digitalRead(pir));
#endif
        printClock();
#ifdef SENSOR_TEST
#ifdef ACTIVE_BUZZER_DRIVER
        Serial.printf("LDR D0=%d | ", digitalRead(ldr));
#else
        Serial.printf("LDR D0=%d | %s | changes=%lu | ", ldrRaw, lightLabel(),
                      (unsigned long)ldrEdges);
        ldrEdges = 0;
#endif
        Serial.printf("PIR=%d | ", pirReady ? previousPir : digitalRead(pir));
        if (!pirReady) {
            Serial.printf("warming up (%lu s left)\n",
                          (unsigned long)((warmupMs - (now - pirStart) + 999) / 1000));
        } else {
            Serial.println(previousPir ? "HIGH (triggered)" : "LOW (idle)");
        }
#endif
    }
    delay(5);
}
